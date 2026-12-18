// ページ内の Mermaid 図(<pre class="mermaid">)を描画する。
// ファイルを直接開いても動くよう、ES モジュールではなく通常のスクリプトとして読み込む
(() => {
  const MERMAID_URL = "https://cdn.jsdelivr.net/npm/mermaid@11.12.0/dist/mermaid.min.js";
  const MIN_SCALE = 0.75;

  const isDark = () => {
    const theme = document.body.dataset.theme;
    if (theme === "dark" || theme === "light") { return theme === "dark"; }
    return window.matchMedia("(prefers-color-scheme: dark)").matches;
  };

  const start = () => {
    const diagrams = [...document.querySelectorAll("pre.mermaid")];
    if (diagrams.length === 0) { return; }

    // 描画すると中身が SVG に置き換わるので、テーマを変えたときのために元の記述を残しておく
    const sources = diagrams.map((e) => e.textContent);
    let drawnDark = null;
    let queue = Promise.resolve();

    const draw = async () => {
      const dark = isDark();
      if (dark === drawnDark) { return; }
      drawnDark = dark;
      mermaid.initialize({ startOnLoad: false, theme: dark ? "dark" : "default" });
      diagrams.forEach((e, i) => {
        e.removeAttribute("data-processed");
        e.textContent = sources[i];
      });
      await mermaid.run({ nodes: diagrams });
      // 幅の広い図が縮みすぎて読めなくならないようにする。はみ出す分は横スクロールで見る
      for (const svg of document.querySelectorAll("pre.mermaid > svg")) {
        svg.style.minWidth = `${svg.viewBox.baseVal.width * MIN_SCALE}px`;
      }
    };
    const requestDraw = () => { queue = queue.then(draw).catch((e) => console.error(e)); };

    const script = document.createElement("script");
    script.src = MERMAID_URL;
    script.onload = () => {
      requestDraw();
      // ライト / ダークの切り替えに合わせて描き直す
      new MutationObserver(requestDraw).observe(document.body, { attributeFilter: ["data-theme"] });
      window.matchMedia("(prefers-color-scheme: dark)").addEventListener("change", requestDraw);
    };
    document.head.appendChild(script);
  };

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", start);
  } else {
    start();
  }
})();
