#include "AquilaShipSpeech.h"
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#include <wrl/client.h>
#include <sapi.h>
THIRD_PARTY_INCLUDES_END
#include "Windows/HideWindowsPlatformTypes.h"
#include "Misc/ScopeExit.h"
#endif

namespace
{
// Cast recordings are indexed by the ship and the SHA-1 of the exact UTF-8 caption.
AquilaShipSpeech::FClip LoadRecording(const FString& Line, bool bGlacier)
{
    const FTCHARToUTF8 Caption(*Line);
    const FString Key = FSHA1::HashBuffer(Caption.Get(), Caption.Length()).ToString().ToLower();
    const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("ShipVoices"),
        bGlacier ? TEXT("glacier") : TEXT("delta"), Key + TEXT(".wav"));
    TArray<uint8> File;
    if (!IFileManager::Get().FileExists(*Path) || !FFileHelper::LoadFileToArray(File, *Path) || File.Num() < 44) return {};

    FWaveModInfo Wave;
    if (!Wave.ReadWaveInfo(File.GetData(), File.Num()) || *Wave.pFormatTag != FWaveModInfo::WAVE_INFO_FORMAT_PCM ||
        *Wave.pBitsPerSample != 16 || *Wave.pChannels != 2 || *Wave.pSamplesPerSec != 44100 ||
        !Wave.SampleDataSize || Wave.SampleDataSize % (2 * sizeof(int16)) != 0) return {};
    AquilaShipSpeech::FClip Clip;
    Clip.Channels = *Wave.pChannels;
    Clip.SampleRate = *Wave.pSamplesPerSec;
    Clip.PCM.Append(Wave.SampleDataStart, Wave.SampleDataSize);
    return Clip;
}
}

AquilaShipSpeech::FClip AquilaShipSpeech::Render(const FString& Line, bool Glacier)
{
    // The last calls are standalone phrases from the approved cast performances.
    const bool Final=Glacier ? Line==TEXT("Stay on this channel with me.") : Line==TEXT("Captain, can you still hear me?");
    if (Final)
    {
        auto Take=LoadRecording(Glacier ? TEXT("I remember. Stay on this channel with me.") :
            TEXT("That hurt. Captain, can you still hear me?"),Glacier);
        const int32 First=FMath::RoundToInt((Glacier ? 1.02 : 1.67)*44100.)*4;
        const int32 End=FMath::RoundToInt((Glacier ? 2.72 : 3.93)*44100.)*4;
        if (Take.PCM.Num()>=End)
        {
            Take.PCM.SetNum(End,EAllowShrinking::No);
            Take.PCM.RemoveAt(0,First,EAllowShrinking::No);
            return Take;
        }
    }
    FClip Recording = LoadRecording(Line, Glacier);
    if (!Recording.PCM.IsEmpty()) return Recording;
#if PLATFORM_WINDOWS
    constexpr int32 SampleRate = 22050;
    using Microsoft::WRL::ComPtr;
    const HRESULT Init=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    if (FAILED(Init) && Init!=RPC_E_CHANGED_MODE) return {};
    ON_SCOPE_EXIT { if (SUCCEEDED(Init)) CoUninitialize(); };
    ComPtr<ISpVoice> Voice;
    ComPtr<ISpStream> Stream;
    ComPtr<IStream> Memory;
    if (FAILED(CoCreateInstance(CLSID_SpVoice,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(Voice.GetAddressOf()))) ||
        FAILED(CoCreateInstance(CLSID_SpStream,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(Stream.GetAddressOf()))) ||
        FAILED(CreateStreamOnHGlobal(nullptr,true,Memory.GetAddressOf()))) return {};
    const WAVEFORMATEX Format={WAVE_FORMAT_PCM,1,SampleRate,2*SampleRate,2,16,0};
    if (FAILED(Stream->SetBaseStream(Memory.Get(),SPDFID_WaveFormatEx,&Format)) || FAILED(Voice->SetOutput(Stream.Get(),false))) return {};
    ComPtr<ISpObjectTokenCategory> Category;
    ComPtr<IEnumSpObjectTokens> Tokens;
    ComPtr<ISpObjectToken> Selected;
    if (SUCCEEDED(CoCreateInstance(CLSID_SpObjectTokenCategory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(Category.GetAddressOf()))) &&
        SUCCEEDED(Category->SetId(SPCAT_VOICES,false)) &&
        SUCCEEDED(Category->EnumTokens(Glacier ? L"Language=409;Gender=Male" : L"Language=409;Gender=Female",nullptr,Tokens.GetAddressOf())) &&
        Tokens->Next(1,Selected.GetAddressOf(),nullptr)==S_OK)
        Voice->SetVoice(Selected.Get());
    Voice->SetRate(Glacier ? -1 : 0);
    if (FAILED(Voice->Speak(*Line,SPF_IS_NOT_XML,nullptr))) return {};
    STATSTG Stat{};
    if (FAILED(Memory->Stat(&Stat,STATFLAG_NONAME)) || Stat.cbSize.QuadPart==0 || Stat.cbSize.QuadPart>SampleRate*2*60 ||
        FAILED(Memory->Seek({},STREAM_SEEK_SET,nullptr))) return {};
    TArray<uint8> PCM;
    PCM.SetNumUninitialized(static_cast<int32>(Stat.cbSize.QuadPart));
    ULONG Count=0;
    if (FAILED(Memory->Read(PCM.GetData(),PCM.Num(),&Count)) || Count!=static_cast<ULONG>(PCM.Num())) return {};
    return {MoveTemp(PCM), SampleRate, 1};
#else
    return {};
#endif
}
