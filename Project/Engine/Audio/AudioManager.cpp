#include "pch.h"
#include "Audio/AudioManager.h"
#include <cassert>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <memory>
#include <stdexcept>
#include "Common/ConvertString.h"
#include "Common/LogManager.h"

#pragma comment(lib,"xaudio2.lib")

#pragma comment(lib, "Mf.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "Mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")

using namespace GameEngine;

namespace {
	// HRESULT が失敗なら、どの処理で失敗したかを付けて例外を投げる
	void ThrowIfFailed(HRESULT hr, const char* what) {
		if (FAILED(hr)) {
			char code[16];
			std::snprintf(code, sizeof(code), "0x%08X", static_cast<unsigned int>(hr));
			throw std::runtime_error(std::string(what) + " failed (hr=" + code + ")");
		}
	}

	// MFCreateWaveFormatExFromMFMediaType が確保したメモリを解放する
	struct CoTaskMemDeleter {
		void operator()(void* p) const { CoTaskMemFree(p); }
	};
}

AudioManager& AudioManager::GetInstance() {
	static AudioManager instance;
	return instance;
}

void AudioManager::Finalize() {
	// 再生中の音声 → グループ → マスターの順に破棄する
	StopAll();

	for (auto& [name, group] : groups_) {
		if (group.submixVoice) {
			group.submixVoice->DestroyVoice();
			group.submixVoice = nullptr;
		}
	}
	groups_.clear();

	if (masterVoice_) {
		masterVoice_->DestroyVoice();
		masterVoice_ = nullptr;
	}

	xAudio2_.Reset();
	SoundUnload();

	MFShutdown();

	CoUninitialize();
}

void AudioManager::Initialize() {

	// MediaFoundationの初期化
	HRESULT result = MFStartup(MF_VERSION, MFSTARTUP_NOSOCKET);
	if (FAILED(result)) {
		LogManager::GetInstance().Log("[Error] MFStartup failed hr=" + std::to_string(result));
	}

	// XAudioエンジンのインスタンスを生成
	result = XAudio2Create(&xAudio2_, 0, XAUDIO2_DEFAULT_PROCESSOR);
	if (FAILED(result)) {
		LogManager::GetInstance().Log("[Error] XAudio2Create failed, audio is disabled. hr=" + std::to_string(result));
		xAudio2_.Reset();
		return;
	}

	// マスターボイスを生成
	result = xAudio2_->CreateMasteringVoice(&masterVoice_);
	if (FAILED(result)) {
		LogManager::GetInstance().Log("[Error] CreateMasteringVoice failed, audio is disabled. hr=" + std::to_string(result));
		masterVoice_ = nullptr;
		xAudio2_.Reset();
		return;
	}
	masterVoice_->SetVolume(masterVolume_);
}

AudioManager::SoundData AudioManager::SoundLoadWave(const std::string& filename) {

	// .wavファイルをバイナリモードで開く
	std::ifstream file(filename, std::ios_base::binary);
	if (!file.is_open()) {
		throw std::runtime_error("cannot open file");
	}

	// RIFFヘッダーの読み込み
	RiffHeader riff = {};
	if (!file.read(reinterpret_cast<char*>(&riff), sizeof(riff))) {
		throw std::runtime_error("file is too small");
	}
	// ファイルがRIFFかチェック
	if (std::strncmp(riff.chunk.id, "RIFF", 4) != 0) {
		throw std::runtime_error("not a RIFF file");
	}
	// タイプがWAVEかチェック
	if (std::strncmp(riff.type, "WAVE", 4) != 0) {
		throw std::runtime_error("not a WAVE file");
	}

	WAVEFORMATEX wfex = {};
	bool hasFormat = false;
	std::vector<BYTE> waveData;
	bool hasData = false;

	// チャンクを順に読み、fmt と data 以外（JUNK、LIST など）は読み飛ばす
	ChunkHeader chunk = {};
	while (!hasData && file.read(reinterpret_cast<char*>(&chunk), sizeof(chunk))) {
		if (chunk.size < 0) {
			throw std::runtime_error("invalid chunk size");
		}
		const uint32_t size = static_cast<uint32_t>(chunk.size);

		if (std::strncmp(chunk.id, "fmt ", 4) == 0) {
			// WAVEFORMATEXTENSIBLEなどでWAVEFORMATEXより大きい場合があるので、まず全体を読む
			std::vector<BYTE> fmtData(size);
			if (!file.read(reinterpret_cast<char*>(fmtData.data()), size)) {
				throw std::runtime_error("fmt chunk is truncated");
			}
			if (size < sizeof(PCMWAVEFORMAT)) {
				throw std::runtime_error("fmt chunk is too small");
			}
			std::memcpy(&wfex, fmtData.data(), (std::min)(static_cast<size_t>(size), sizeof(wfex)));

			if (wfex.wFormatTag == WAVE_FORMAT_EXTENSIBLE) {
				// 拡張形式はSubFormatを見て通常の形式に置き換える
				if (size < sizeof(WAVEFORMATEXTENSIBLE)) {
					throw std::runtime_error("WAVE_FORMAT_EXTENSIBLE chunk is too small");
				}
				WAVEFORMATEXTENSIBLE ext = {};
				std::memcpy(&ext, fmtData.data(), sizeof(ext));
				// SubFormatのGUIDは先頭2バイトが形式タグで、残りは共通の値になっている
				static const GUID kSubFormatPcm = { WAVE_FORMAT_PCM, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };
				static const GUID kSubFormatFloat = { WAVE_FORMAT_IEEE_FLOAT, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };
				if (ext.SubFormat == kSubFormatPcm) {
					wfex.wFormatTag = WAVE_FORMAT_PCM;
				} else if (ext.SubFormat == kSubFormatFloat) {
					wfex.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
				} else {
					throw std::runtime_error("unsupported WAVE_FORMAT_EXTENSIBLE sub format");
				}
			}
			if (wfex.wFormatTag != WAVE_FORMAT_PCM && wfex.wFormatTag != WAVE_FORMAT_IEEE_FLOAT) {
				throw std::runtime_error("unsupported wave format tag " + std::to_string(wfex.wFormatTag));
			}
			// PCMとIEEE floatは追加情報を持たない
			wfex.cbSize = 0;
			hasFormat = true;
		} else if (std::strncmp(chunk.id, "data", 4) == 0) {
			// Dataチャンクのデータ部の読み込み
			waveData.resize(size);
			if (!file.read(reinterpret_cast<char*>(waveData.data()), size)) {
				throw std::runtime_error("data chunk is truncated");
			}
			hasData = true;
			continue;
		} else {
			// 必要のないチャンクは読み飛ばす
			file.seekg(size, std::ios_base::cur);
		}

		// チャンクは2バイト境界に揃えられるので、奇数サイズなら1バイト詰め物を飛ばす
		if (size & 1) {
			file.seekg(1, std::ios_base::cur);
		}
	}

	if (!hasFormat) {
		throw std::runtime_error("fmt chunk not found");
	}
	if (!hasData) {
		throw std::runtime_error("data chunk not found");
	}

	// returnする為の音声データ
	SoundData soundData = {};
	soundData.wfex = wfex;
	soundData.bufferSize = static_cast<unsigned int>(waveData.size());
	soundData.pBuffer = std::move(waveData);
	soundData.name = filename;
	soundData.type = WAV;

	return soundData;
}

void AudioManager::SoundUnload() {
	soundData_.clear();
}

uint32_t AudioManager::Load(const std::string& fileName) {

	// データ数が0でなく、同じ音声データがあればその配列番号を返す
	if (soundData_.size() != 0) {
		for (uint32_t i = 0; i < soundData_.size(); ++i) {
			if (soundData_.at(i).name == fileName) {
				return i;
			}
		}
	}

	// 拡張子からファイルタイプを判別
	std::filesystem::path path(fileName);
	std::string extension = path.extension().string();
	std::transform(extension.begin(), extension.end(), extension.begin(),
		[](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });

	// 各拡張子をロード
	if (extension == ".wav") {
		soundData_.push_back(SoundLoadWave(fileName));
	} else if (extension == ".mp3") {
		soundData_.push_back(SoundLoadMp3(ConvertString(fileName)));
	} else {
		// サポートしていない拡張子への対応
		throw std::runtime_error("Unsupported audio format: " + extension);
	}

	// 読み込んだデータが格納されている配列番号を返す
	return uint32_t(soundData_.size() - 1);
}

AudioManager::SoundData AudioManager::SoundLoadMp3(const std::wstring path) {
	using Microsoft::WRL::ComPtr;

	SoundData soundData = {};

	// 音声データを登録
	soundData.type = MP3;
	soundData.name = ConvertString(path);

	// ソースリーダーの作成
	ComPtr<IMFSourceReader> sourceReader;
	ThrowIfFailed(MFCreateSourceReaderFromURL(path.c_str(), nullptr, &sourceReader), "MFCreateSourceReaderFromURL");

	// PCMで出力するようにメディアタイプを設定する
	ComPtr<IMFMediaType> requestType;
	ThrowIfFailed(MFCreateMediaType(&requestType), "MFCreateMediaType");
	ThrowIfFailed(requestType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio), "SetGUID(MAJOR_TYPE)");
	ThrowIfFailed(requestType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM), "SetGUID(SUBTYPE)");
	ThrowIfFailed(sourceReader->SetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), nullptr, requestType.Get()), "SetCurrentMediaType");

	// 実際に決まったメディアタイプからWAVEFORMATEXを作る
	ComPtr<IMFMediaType> currentType;
	ThrowIfFailed(sourceReader->GetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), &currentType), "GetCurrentMediaType");

	WAVEFORMATEX* rawWaveFormat = nullptr;
	ThrowIfFailed(MFCreateWaveFormatExFromMFMediaType(currentType.Get(), &rawWaveFormat, nullptr), "MFCreateWaveFormatExFromMFMediaType");
	std::unique_ptr<WAVEFORMATEX, CoTaskMemDeleter> waveFormat(rawWaveFormat);

	// データ読み込み
	std::vector<BYTE> bufferData;
	while (true) {
		ComPtr<IMFSample> sample;
		DWORD streamFlags = 0;
		ThrowIfFailed(sourceReader->ReadSample(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), 0, nullptr, &streamFlags, nullptr, &sample), "ReadSample");

		if (streamFlags & MF_SOURCE_READERF_ERROR) {
			throw std::runtime_error("ReadSample reported a stream error");
		}
		if (streamFlags & MF_SOURCE_READERF_ENDOFSTREAM) {
			break;
		}
		// ストリームの途切れ目などでは、成功してもサンプルが無いことがある
		if (!sample) {
			continue;
		}

		ComPtr<IMFMediaBuffer> mediaBuffer;
		ThrowIfFailed(sample->ConvertToContiguousBuffer(&mediaBuffer), "ConvertToContiguousBuffer");

		BYTE* pBuffer = nullptr;
		DWORD cbCurrentLength = 0;
		ThrowIfFailed(mediaBuffer->Lock(&pBuffer, nullptr, &cbCurrentLength), "Lock");
		// データを一時バッファに追加
		bufferData.insert(bufferData.end(), pBuffer, pBuffer + cbCurrentLength);
		mediaBuffer->Unlock();
	}

	if (bufferData.empty()) {
		throw std::runtime_error("no audio data");
	}

	LogManager::GetInstance().Log("Loaded MP3: " + soundData.name + " bytes=" + std::to_string(bufferData.size())
		+ " formatTag=" + std::to_string(waveFormat->wFormatTag) + " cbSize=" + std::to_string(waveFormat->cbSize));

	soundData.wfex = *waveFormat;
	soundData.pBuffer = std::move(bufferData);
	soundData.bufferSize = static_cast<UINT32>(soundData.pBuffer.size());

	return soundData;
}

void AudioManager::Play(uint32_t soundHandle, float volume, bool isloop, const std::string& groupName) {

	// 範囲外のハンドルは再生しない
	if (soundHandle >= soundData_.size()) {
		LogManager::GetInstance().Log("Invalid sound handle: " + std::to_string(soundHandle));
		return;
	}

	// 再生が終わったボイスを片付ける
	CleanupFinishedVoices();

	const SoundData& soundData = soundData_[soundHandle];

	// 指定したグループに出力するSourceVoiceを生成
	// WAV・MP3ともに読み込み時にPCMへ変換済みなので、同じ処理で再生できる
	IXAudio2SourceVoice* pSourceVoice = CreateSourceVoice(soundData, groupName);
	if (!pSourceVoice) {
		return;
	}

	// 再生する波形データの設定
	XAUDIO2_BUFFER buffer{};
	buffer.pAudioData = soundData.pBuffer.data();
	buffer.AudioBytes = soundData.bufferSize;
	buffer.Flags = XAUDIO2_END_OF_STREAM;
	buffer.LoopCount = isloop ? XAUDIO2_LOOP_INFINITE : 0;

	HRESULT result = pSourceVoice->SubmitSourceBuffer(&buffer);
	if (FAILED(result)) {
		LogManager::GetInstance().Log("SubmitSourceBuffer failed: " + soundData.name + " hr=" + std::to_string(result));
		pSourceVoice->DestroyVoice();
		return;
	}

	// この音声個別の音量を設定
	pSourceVoice->SetVolume(std::clamp(volume, 0.0f, 1.0f));

	// 再生する
	result = pSourceVoice->Start();
	if (FAILED(result)) {
		LogManager::GetInstance().Log("Start failed: " + soundData.name + " hr=" + std::to_string(result));
		pSourceVoice->DestroyVoice();
		return;
	}

	// 管理テーブルに登録
	activeVoices_[soundHandle].push_back(pSourceVoice);
}

void AudioManager::Stop(const uint32_t& soundHandle) {
	auto it = activeVoices_.find(soundHandle);
	if (it != activeVoices_.end()) {
		// 同じハンドルで再生中のボイスを全て破棄する
		for (IXAudio2SourceVoice* pSourceVoice : it->second) {
			DestroySourceVoice(pSourceVoice);
		}
		activeVoices_.erase(it); // 管理から削除
	}
}

void AudioManager::StopAll() {
	// 管理している全てのボイスを停止・破棄する
	for (auto& [handle, voices] : activeVoices_) {
		for (IXAudio2SourceVoice* pSourceVoice : voices) {
			DestroySourceVoice(pSourceVoice);
		}
	}

	// マップをクリアして、再生中の情報をリセット
	activeVoices_.clear();
}

bool AudioManager::IsPlay(const uint32_t& soundHandle) {
	// 再生中のボイスを探す
	auto it = activeVoices_.find(soundHandle);
	if (it == activeVoices_.end()) {
		return false;
	}

	// 1つでも再生中のボイスがあれば再生中
	for (IXAudio2SourceVoice* pSourceVoice : it->second) {
		if (IsVoicePlaying(pSourceVoice)) {
			return true;
		}
	}
	return false;
}

void AudioManager::RegisterGroup(const std::string& groupName, float volume) {

	if (groupName.empty()) {
		LogManager::GetInstance().Log("Audio group name is empty");
		return;
	}

	// 同名のグループが登録されている場合は音量だけ更新する
	if (HasGroup(groupName)) {
		SetGroupVolume(groupName, volume);
		return;
	}

	// 音を出せない状態でも、音量の設定と取得はできるようにグループだけ登録しておく
	if (!IsAvailable()) {
		VoiceGroup group;
		group.volume = std::clamp(volume, 0.0f, 1.0f);
		groups_[groupName] = group;
		return;
	}

	// マスターボイスと同じチャンネル数・サンプルレートでサブミックスを作成
	XAUDIO2_VOICE_DETAILS details{};
	masterVoice_->GetVoiceDetails(&details);

	VoiceGroup group;
	HRESULT result = xAudio2_->CreateSubmixVoice(&group.submixVoice, details.InputChannels, details.InputSampleRate);
	if (FAILED(result)) {
		LogManager::GetInstance().Log("CreateSubmixVoice failed: " + groupName + " hr=" + std::to_string(result));
		assert(SUCCEEDED(result));
		return;
	}

	// 音量を設定
	group.volume = std::clamp(volume, 0.0f, 1.0f);
	group.submixVoice->SetVolume(group.volume);

	groups_[groupName] = group;
}

void AudioManager::SetGroupVolume(const std::string& groupName, float volume) {
	auto it = groups_.find(groupName);
	if (it == groups_.end()) {
		LogManager::GetInstance().Log("Audio group not found: " + groupName);
		return;
	}
	it->second.volume = std::clamp(volume, 0.0f, 1.0f);
	if (it->second.submixVoice) {
		it->second.submixVoice->SetVolume(it->second.volume);
	}
}

float AudioManager::GetGroupVolume(const std::string& groupName) const {
	auto it = groups_.find(groupName);
	return (it != groups_.end()) ? it->second.volume : 1.0f;
}

bool AudioManager::HasGroup(const std::string& groupName) const {
	return groups_.contains(groupName);
}

void AudioManager::SetMasterVolume(float volume) {
	masterVolume_ = std::clamp(volume, 0.0f, 1.0f);
	if (masterVoice_) {
		masterVoice_->SetVolume(masterVolume_);
	}
}

IXAudio2SourceVoice* AudioManager::CreateSourceVoice(const SoundData& soundData, const std::string& groupName) {
	// 音を出せない状態では何もしない
	if (!IsAvailable()) {
		return nullptr;
	}

	IXAudio2SourceVoice* pSourceVoice = nullptr;
	HRESULT result = S_OK;

	// 出力先のグループを探す
	auto it = groups_.find(groupName);
	if (it != groups_.end()) {
		// グループのサブミックスに出力する
		XAUDIO2_SEND_DESCRIPTOR send{ 0, it->second.submixVoice };
		XAUDIO2_VOICE_SENDS sends{ 1, &send };
		result = xAudio2_->CreateSourceVoice(&pSourceVoice, &soundData.wfex, 0, XAUDIO2_DEFAULT_FREQ_RATIO, nullptr, &sends);
	} else {
		// 未登録の名前が指定された場合はログを出し、マスターに直接出力する
		if (!groupName.empty()) {
			LogManager::GetInstance().Log("Audio group not found, output to master: " + groupName);
		}
		result = xAudio2_->CreateSourceVoice(&pSourceVoice, &soundData.wfex);
	}

	if (FAILED(result)) {
		LogManager::GetInstance().Log("CreateSourceVoice failed: " + soundData.name + " hr=" + std::to_string(result));
		assert(SUCCEEDED(result));
		return nullptr;
	}
	return pSourceVoice;
}

void AudioManager::DestroySourceVoice(IXAudio2SourceVoice* voice) {
	if (!voice) {
		return;
	}
	// 再生停止
	voice->Stop(0);
	// バッファをフラッシュ
	voice->FlushSourceBuffers();
	// ボイスを削除
	voice->DestroyVoice();
}

void AudioManager::CleanupFinishedVoices() {
	for (auto it = activeVoices_.begin(); it != activeVoices_.end();) {
		std::vector<IXAudio2SourceVoice*>& voices = it->second;

		// 再生が終わったボイスを破棄して取り除く
		std::erase_if(voices, [this](IXAudio2SourceVoice* voice) {
			if (IsVoicePlaying(voice)) {
				return false;
			}
			DestroySourceVoice(voice);
			return true;
			});

		// ボイスが無くなったハンドルは管理から外す
		if (voices.empty()) {
			it = activeVoices_.erase(it);
		} else {
			++it;
		}
	}
}

bool AudioManager::IsVoicePlaying(IXAudio2SourceVoice* voice) {
	if (!voice) {
		return false;
	}
	XAUDIO2_VOICE_STATE state{};
	voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
	// BuffersQueued が 0 なら再生終了
	return (state.BuffersQueued > 0);
}

void AudioManager::RegisterAudio(const std::string& fileName) {

	std::string audioName = GetFileName(fileName);

	// 同名のモデルが登録されている場合は早期リターン
	auto getName = nameToHandles_.find(audioName);
	if (getName != nameToHandles_.end()) {
		return;
	}

	// ロードする。1つ読めなくてもゲームは続けられるので、ログを残して登録しない
	uint32_t handle = kInvalidHandle;
	try {
		handle = Load(fileName);
	}
	catch (const std::exception& e) {
		LogManager::GetInstance().Log("[Error] Failed to load audio : " + fileName + " (" + e.what() + ")");
		return;
	}

	// 登録する
	nameToHandles_[audioName] = handle;
}

void AudioManager::LoadAllAudio() {
	namespace fs = std::filesystem;
	const std::string kDirectoryPath = "Resources/Sounds/";

	// Soundsのフォルダが存在するか確認する
	if (!fs::exists(kDirectoryPath)) {
		LogManager::GetInstance().Log("Audio directory not found, skipping LoadAllAudio: " + kDirectoryPath);
		return;
	}

	LogManager::GetInstance().Log("Start Loading All Audios from: " + kDirectoryPath);

	// Soundsのフォルダにある音声ファイルとフォルダを検索
	for (const auto& entry : fs::recursive_directory_iterator(kDirectoryPath)) {

		// 音声を登録、ロードする
		if (entry.is_regular_file() && IsAudioFile(entry.path())) {
			// ファイルパスを取得する
			std::string filePath = entry.path().string();
			// 登録
			RegisterAudio(filePath);
		}
	}

	LogManager::GetInstance().Log("End Loading All Audios");
}

std::string AudioManager::GetFileName(const std::string& fullPath) {
	return std::filesystem::path(fullPath).filename().string();
}

uint32_t AudioManager::GetHandleByName(const std::string& name) const {
	auto getHandle = nameToHandles_.find(name);
	if (getHandle == nameToHandles_.end()) {
		// 0 を返すと別の音が鳴ってしまうので、無効なハンドルを返す
		LogManager::GetInstance().Log("[Warning] Audio not found : " + name);
		return kInvalidHandle;
	}
	return getHandle->second;
}

bool AudioManager::IsAudioFile(const std::filesystem::path& path) {
	std::string ext = path.extension().string();
	std::transform(ext.begin(), ext.end(), ext.begin(),
		[](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
	return ext == ".wav" || ext == ".mp3";
}
