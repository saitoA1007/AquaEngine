# AquaEngine.vcxproj.filters を作り直すスクリプト
# AquaEngine.vcxproj に登録されている項目を、実際のフォルダと同じ構成に分類する。
# 使い方 : FilterOrganization.bat を実行する
# 注意   : Windows PowerShell で日本語が文字化けしないように、このファイルは UTF-8(BOM付き) で保存する

param(
    # 対象のプロジェクトファイル
    [string]$ProjectPath = (Join-Path $PSScriptRoot '..\..\..\AquaEngine.vcxproj')
)

$ErrorActionPreference = 'Stop'

# 登録漏れを調べるフォルダ
$sourceFolders = @('Engine', 'Application')
# 分類の対象にしない項目
$ignoreItems = @('Filter', 'ProjectConfiguration', 'ProjectReference', 'Reference')

try {
    $projectPath = (Resolve-Path -LiteralPath $ProjectPath).ProviderPath
    $filtersPath = "$projectPath.filters"
    $root = Split-Path $projectPath

    # ===== vcxprojに登録されている項目を集める =====
    $project = New-Object System.Xml.XmlDocument
    $project.Load($projectPath)

    $itemsByType = New-Object 'System.Collections.Generic.SortedDictionary[string,object]' ([StringComparer]::Ordinal)
    $registered = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)

    foreach ($node in $project.SelectNodes("/*/*[local-name()='ItemGroup']/*[@Include]")) {
        if ($ignoreItems -contains $node.LocalName) { continue }

        $path = $node.GetAttribute('Include').Replace('/', '\')
        # 同じファイルが2回登録されていたら1つにまとめる
        if (-not $registered.Add($path)) { continue }

        if (-not $itemsByType.ContainsKey($node.LocalName)) {
            $itemsByType[$node.LocalName] = New-Object 'System.Collections.Generic.List[string]'
        }
        $itemsByType[$node.LocalName].Add($path)
    }
    if ($registered.Count -eq 0) { throw "項目が見つかりません : $projectPath" }

    # ファイルの場所から分類名を求める。プロジェクト直下や外にあるファイルは分類しない
    function Get-FilterName([string]$path) {
        if ($path.StartsWith('..') -or $path.Contains('$(') -or [System.IO.Path]::IsPathRooted($path)) { return '' }
        return [System.IO.Path]::GetDirectoryName($path)
    }

    # ===== 使う分類を、途中の階層も含めて集める =====
    $filterNames = New-Object 'System.Collections.Generic.SortedSet[string]' ([StringComparer]::OrdinalIgnoreCase)
    foreach ($path in $registered) {
        $name = Get-FilterName $path
        while ($name) {
            [void]$filterNames.Add($name)
            $name = [System.IO.Path]::GetDirectoryName($name)
        }
    }

    # ===== 今ある分類のIDを引き継ぐ(毎回変わると差分が大きくなるため) =====
    $ids = New-Object 'System.Collections.Generic.Dictionary[string,string]' ([StringComparer]::OrdinalIgnoreCase)
    $before = ''
    if (Test-Path -LiteralPath $filtersPath) {
        $before = [System.IO.File]::ReadAllText($filtersPath)
        $current = New-Object System.Xml.XmlDocument
        $current.Load($filtersPath)
        foreach ($node in $current.SelectNodes("//*[local-name()='Filter'][@Include]")) {
            $id = $node.SelectSingleNode("*[local-name()='UniqueIdentifier']")
            if ($id) { $ids[$node.GetAttribute('Include')] = $id.InnerText }
        }
    }

    # ===== XMLを作る =====
    $lines = New-Object 'System.Collections.Generic.List[string]'
    $lines.Add('<Project ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')

    $lines.Add('  <ItemGroup>')
    foreach ($name in $filterNames) {
        $id = if ($ids.ContainsKey($name)) { $ids[$name] } else { '{' + [guid]::NewGuid().ToString() + '}' }
        $lines.Add("    <Filter Include=""$([System.Security.SecurityElement]::Escape($name))"">")
        $lines.Add("      <UniqueIdentifier>$id</UniqueIdentifier>")
        $lines.Add('    </Filter>')
    }
    $lines.Add('  </ItemGroup>')

    foreach ($type in $itemsByType.Keys) {
        $paths = $itemsByType[$type]
        $paths.Sort([StringComparer]::OrdinalIgnoreCase)

        $lines.Add('  <ItemGroup>')
        foreach ($path in $paths) {
            $include = [System.Security.SecurityElement]::Escape($path)
            $name = [System.Security.SecurityElement]::Escape((Get-FilterName $path))
            if ($name) {
                $lines.Add("    <$type Include=""$include"">")
                $lines.Add("      <Filter>$name</Filter>")
                $lines.Add("    </$type>")
            } else {
                $lines.Add("    <$type Include=""$include"" />")
            }
        }
        $lines.Add('  </ItemGroup>')
    }
    $lines.Add('</Project>')

    # ===== 保存する。内容が同じなら書き込まない =====
    $after = ($lines -join "`r`n") + "`r`n"
    if ($before -ceq $after) {
        Write-Host '変更はありません'
    } else {
        [System.IO.File]::WriteAllText($filtersPath, $after, (New-Object System.Text.UTF8Encoding $true))
        Write-Host 'フィルターを更新しました'
    }
    Write-Host "  分類 : $($filterNames.Count) 個 / ファイル : $($registered.Count) 個"

    # ===== プロジェクトとディスクの食い違いを知らせる(自動では直さない) =====
    $missing = @($registered | Where-Object { -not $_.Contains('$(') -and -not (Test-Path -LiteralPath (Join-Path $root $_)) } | Sort-Object)
    if ($missing.Count -gt 0) {
        Write-Host '[注意] プロジェクトに登録されていますが、ファイルがありません' -ForegroundColor Yellow
        $missing | ForEach-Object { Write-Host "  $_" }
    }

    $unregistered = @(foreach ($folder in $sourceFolders) {
        $folderPath = Join-Path $root $folder
        if (-not (Test-Path -LiteralPath $folderPath)) { continue }
        Get-ChildItem -LiteralPath $folderPath -Recurse -File |
            Where-Object { @('.cpp', '.c', '.h', '.hpp') -contains $_.Extension } |
            ForEach-Object { $_.FullName.Substring($root.Length + 1) } |
            Where-Object { -not $registered.Contains($_) }
    })
    if ($unregistered.Count -gt 0) {
        Write-Host '[注意] ファイルはありますが、プロジェクトに登録されていません' -ForegroundColor Yellow
        $unregistered | ForEach-Object { Write-Host "  $_" }
    }
    # 注意を読めるように、注意があるときは2を返してbat側で止める
    if ($missing.Count -gt 0 -or $unregistered.Count -gt 0) { exit 2 }
    exit 0
}
catch {
    Write-Host "[エラー] $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
