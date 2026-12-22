#include "AquilaExchange.h"
#include "AquilaShipSpeech.h"
#include "Async/Async.h"

namespace AquilaDialogue
{
    using FMix=FAquilaExchange::FMix;
    // Keep the centre intelligible. The choir has two quieter, detuned voices.
    // Mera's second path is a short filtered repeat. The core is lower, to the left.
    static bool Speak(FMix& Out,const FString& Text,bool Core,bool Linked)
    {
        const auto Clip=AquilaShipSpeech::LocalVoice(Text,Core,Core ? 1 : Linked ? 0 : -1);
        if (Clip.SampleRate!=FMix::Rate || Clip.Channels!=1 || Clip.PCM.Num()<1000) return false;
        const int16* Data=reinterpret_cast<const int16*>(Clip.PCM.GetData());
        int32 Start=0, End=Clip.PCM.Num()/2;
        auto Loud=[Data](int32 I){return FMath::Abs(int32(Data[I]));};
        while (Start<End && Loud(Start)<72) ++Start;
        while (End>Start && Loud(End-1)<72) --End;
        if (End-Start<1000) return false;
        Start=FMath::Max(0,Start-450);
        End=FMath::Min(Clip.PCM.Num()/2,End+720);
        int32 Peak=1;
        for (int32 I=Start;I<End;++I) Peak=FMath::Max(Peak,Loud(I));
        const double Speed=Core ? .89 : Linked ? 1.055 : .973;
        const double Gain=FMath::Min(5.,22500./Peak);
        const int32 Samples=FMath::CeilToInt((End-Start)/Speed);
        auto Read=[&](double Offset)
        {
            if (Offset<0. || Offset>=End-Start-1) return 0.;
            const int32 I=int32(Offset);
            return FMath::Lerp(double(Data[Start+I]),double(Data[Start+I+1]),Offset-I)*Gain;
        };
        const int32 Base=Out.Stereo.AddUninitialized((Samples+5200)*2);
        for (int32 I=0;I<Samples+5200;++I)
        {
            const double Dry=Read(I*Speed);
            const double Echo=Read((I-1800)*Speed)*.078+Read((I-3856)*Speed)*.043;
            const double Left=Core ? .12*Read((I-446)*Speed) :
                Linked ? .18*Read((I-612)*Speed) : .235*Read((I-951)*(Speed-.012));
            const double Right=Core ? .19*Read((I-807)*Speed) :
                Linked ? .095*Read((I-272)*Speed) : .24*Read((I-1281)*(Speed+.014));
            auto Pack=[](double V){return int16(FMath::Clamp(V,-32000.,32000.));};
            Out.Stereo[Base+2*I]=Pack(Dry*(Core ? .96 : .78)+Left+Echo);
            Out.Stereo[Base+2*I+1]=Pack(Dry*(Core ? .78 : .96)+Right+Echo);
        }
        return true;
    }
}

void FAquilaExchange::Start(const FString& First,const FString& Answer,bool Linked,bool Incoming)
{
    bDelegateFirst=Incoming;
    Pending=Async(EAsyncExecution::ThreadPool,[First,Answer,Linked,Incoming]()
    {
        FMix Result;
        Result.Stereo.AddZeroed(2*4410);
        if (!AquilaDialogue::Speak(Result,First,!Incoming,Linked)) return FMix{};
        Result.Stereo.AddZeroed(2*2205);
        Result.Reply=Result.Length();
        if (!AquilaDialogue::Speak(Result,Answer,Incoming,Linked)) return FMix{};
        return Result;
    });
}

double FAquilaExchange::FMix::Energy(double At) const
{
    // Use a short window of the actual playback samples for jaw and light movement.
    const int32 I=FMath::RoundToInt(At*Rate);
    const int32 First=FMath::Max(0,I-480), Last=FMath::Min(I+580,Stereo.Num()/2);
    if (First>=Last) return 0.;
    double Sum=0.;
    for (int32 J=First;J<Last;J+=3) Sum+=FMath::Square(double(Stereo[J*2]));
    return FMath::Clamp(FMath::Sqrt(Sum*3./(Last-First))/3900.,0.,1.);
}
