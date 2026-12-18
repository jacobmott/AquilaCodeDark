// Development capture only. The review camera is separate from the visitor.
// Fixed 30 Hz game time. Only shuttle transits sample fewer frames.
bool FAquilaTreasureWalk::Shoot()
{
    auto& Hold=G.Cargo;
    auto* R=P.TreasureRoom.Get();
    const bool Reel=FParse::Param(FCommandLine::Get(),TEXT("AquilaRewardReel"));
    auto Frame=[&]()
    {
        FScreenshotRequest::RequestScreenshot(Path/FString::Printf(TEXT("Hold%04d.png"),Take++),true,false);
    };
    if (Stage==2)
    {
        if (R || !P.GetController()) return Fail(TEXT("Lost the viewer between trips"));
        G.StartDuel(FAquilaDuelLoadout::Carriers(),true);
        P.ResetSessionView();
        G.bFastDuel=false;
        P.ToggleMovieNight();
        P.bHideCarrierHud=true;
        Stage=3;
        Clock=0;
        return false;
    }
    if (Stage==3)
    {
        if (G.HistoryStatus.IsEmpty())
        {
            if (G.Campaign.BattleTime>900.) return Fail(TEXT("Carrier duel stalled"));
            if (G.Campaign.BattleTime<4.) return false;
            if (!Reel && Clock++<180) Frame();
            else for (int32 I=0;I<6 && G.HistoryStatus.IsEmpty();++I) G.Tick(.25f);
            return false;
        }
        if (!G.ReturnToMenu()) return Fail(TEXT("Cannot return from carrier duel"));
        P.ResetSessionView();
        G.ListHistory();
        if (G.History.Num()!=1 || G.History[0].bArena || (G.History[0].Lost!=1 && G.History[0].Lost!=2))
            return Fail(TEXT("No recoverable wreck"));
        Wreck=G.History[0].Id;
        P.EnterTreasureRoom();
        Stage=4;
        Clock=0;
        return false;
    }
    if (!R || !R->Visitor) return Fail(TEXT("No cargo deck"));
    if (R->Loading) return false;
    if (Stage==5)
    {
        if (!SameStock() || !Hold.bSuit || !Hold.Recovered.Contains(Wreck) || R->WreckId.IsValid())
            return Fail(TEXT("Hold changed after reopening"));
        P.LeaveTreasureRoom();
        UE_LOG(LogTemp,Display,TEXT("Treasure Room | filmed %d frames | %d units | shipment and stock verified"),Take,Hold.Total());
        return true;
    }
    auto* PC=Cast<APlayerController>(R->Visitor->GetController());
    if (!PC) return Fail(TEXT("No visitor controller"));
    const bool Recovery=Stage==4;
    if (!Lens.IsValid())
    {
        if (Recovery && (!SameStock() || !Hold.bSuit || R->WreckId!=Wreck)) return Fail(TEXT("Wrong wreck"));
        Lens=G.GetWorld()->SpawnActor<ACameraActor>();
        if (!Lens.IsValid()) return Fail(TEXT("Camera unavailable"));
        Lens->GetCameraComponent()->bConstrainAspectRatio=false;
        PC->SetViewTarget(Lens.Get());
        Clock=-24;
        UE_LOG(LogTemp,Display,TEXT("Hold camera | %d | %s"),Take,Recovery ? TEXT("salvage") : TEXT("planet trips"));
    }

    const int32 N=Clock++;
    if (N==(Recovery ? 1365 : 1380))
    {
        Before=Hold;
        PC->SetViewTarget(R->Visitor);
        Lens->Destroy();
        Lens.Reset();
        P.LeaveTreasureRoom();
        Stage=Recovery ? 5 : 2;
        if (Recovery) P.EnterTreasureRoom();
        Wait=12;
        return false;
    }

    // Use the same plate hit tests, inventory transactions, timers and lid animation as the normal visit.
    auto Hover=[&](int32 K)
    {
        const int32 Old=R->Hover;
        R->Hover=K;
        R->Highlight(Old);
        R->Highlight(K);
    };
    auto Select=[&](int32 K)
    {
        Hover(INDEX_NONE);
        UE_LOG(LogTemp,Display,TEXT("Hold action | frame %d | key %d | selected %d | stock %d"),Take,K,R->Tier,Hold.Total());
        return Press(K);
    };
    auto Unseal=[&](int32 Low,int32 High)
    {
        Hover(INDEX_NONE);
        const int32 Grade=R->Tier;
        if (Grade<Low || Grade>High || Hold.Job!=INDEX_NONE || Hold.Boxes[Grade]!=1) return false;
        Before=Hold;
        Opened=Grade;
        if (!Select(Room::OpenCrate) || !R->bOpening) return false;
        UE_LOG(LogTemp,Display,TEXT("Hold reward | frame %d | %s | %d units | total %d"),Take,Hold.Grade(Grade),
            Hold.Total()-Before.Total(),Hold.Total());
        return true;
    };
    if (!Recovery)
    {
        if (N==108) Hover(Room::Garden);
        if (N==150 && (!Select(Room::Garden) || Hold.Job!=0)) return Fail(TEXT("Vale launch"));
        if (N==458) Hover(Room::OpenCrate);
        if (N==490 && !Unseal(0,1)) return Fail(TEXT("Vale seal"));
        if (N==635 && !Received()) return Fail(TEXT("Vale award"));
        if (N==645) Hover(Room::Suit);
        if (N==676)
        {
            const int32 Units=Hold.Total();
            if (!Select(Room::Suit) || !Hold.bSuit || Hold.Total()!=Units-5) return Fail(TEXT("Suit trade"));
        }
        if (N==742) Hover(Room::Barren);
        if (N==785 && (!Select(Room::Barren) || Hold.Job!=1)) return Fail(TEXT("Rime launch"));
        if (N==1187) Hover(Room::OpenCrate);
        if (N==1220 && !Unseal(2,4)) return Fail(TEXT("Rime seal"));
        if (N==1375 && !Received()) return Fail(TEXT("Rime award"));
    }
    else
    {
        if (N==49) Hover(Room::Wreck);
        if (N==90 && (!Select(Room::Wreck) || Hold.Job!=2)) return Fail(TEXT("Salvage launch"));
        if (N==558)
        {
            if (!Hold.Recovered.Contains(Wreck)) return Fail(TEXT("Unclaimed wreck"));
            for (int32 Count : Hold.Boxes) if (Count!=1) return Fail(TEXT("Missing crate"));
        }
        if (N==645) Hover(Room::OpenCrate);
        if (N==680 && !Unseal(5,5)) return Fail(TEXT("Legendary seal"));
        if (N==860 && (!Received() || R->Shown!=6)) return Fail(TEXT("Legendary receipt"));
        if (N==884) Hover(Room::Bin4);
        if (N==914 && !Select(Room::Bin4)) return Fail(TEXT("Orange bin"));
        if (N==945 && !Unseal(4,4)) return Fail(TEXT("Orange seal"));
        if (N==1065 && (!Received() || R->Shown!=5)) return Fail(TEXT("Orange receipt"));
        if (N==1076) Hover(Room::Stock);
        if (N==1106 && (!Select(Room::Stock) || !R->bStock)) return Fail(TEXT("Stock view"));
    }
    struct FView { FVector Eye,Aim; double Fov; };
    auto Mix=[N](int32 A,int32 B,const FView& From,const FView& To)->FView
    {
        const double U=FMath::SmoothStep(double(A),double(B),double(N));
        return {FMath::Lerp(From.Eye,To.Eye,U),FMath::Lerp(From.Aim,To.Aim,U),FMath::Lerp(From.Fov,To.Fov,U)};
    };
    const FView Wide={{-5.62,0,1.86},{0,0,1.57},81};
    const FView Left={{-3.8,-2.48,2.21},{1.44,-3.17,2.50},70};
    const FView Flight={{-3.25,-3.21,2.38},{1.44,-3.17,2.49},74};
    const FView Desk={{-3.75,0,1.91},{-1.94,0,.81},69};
    const FView Suit={{-3.86,-1.48,1.83},{-2.27,-1.94,.78},73};
    const FView Bins={{-3.77,1.48,1.83},{-2.27,1.94,.80},73};
    const FView Close={{-2.38,-.63,1.64},{0,0,1.24},68};
    const FView Latch={{-2.42,.76,1.81},{0,0,1.29},70};
    const FView Center={{-4.57,0.,1.91},{-.39,0.,2.12},73};
    const FView Show={{-4.14,.22,2.08},{-.48,0.,2.21},76};
    const FView Solo={{-2.87,-.46,2.78},{-.39,0.,2.69},66};
    const FView Right={{-3.86,2.47,2.21},{1.44,3.17,2.49},69};
    const FView Stock={{-3.07,3.17,2.4},{1.44,3.17,2.50},74};
    FView View=Wide;
    int32 Stride=1, Start=0;
    if (!Recovery)
    {
        if (N<95) View=Mix(-4,98,{{-7.67,-1.07,2.31},{0,0,1.73},76},Wide);
        else if (N<150) View=Mix(95,145,Left,Flight);
        else if (N<420) {View=Flight; Start=150; Stride=3;}
        else if (N<490) View=Mix(420,481,Wide,{{-4.86,0,2.03},{0,0,1.31},72});
        else if (N<558) View=Mix(500,558,Close,Center);
        else if (N<635) View=Mix(558,635,Center,{{-3.36,.3,2.52},{-.39,0.,2.35},71});
        else if (N<710) View=Mix(635,690,{{-4.2,-1.23,1.92},{-2.27,-1.94,.77},77},Suit);
        else if (N<785) View=Mix(710,771,Left,Flight);
        else if (N<1145) {View=Flight; Start=785; Stride=4;}
        else if (N<1184) View=Wide;
        else if (N<1220) View=Desk;
        else if (N<1300) View=Mix(1226,1300,Latch,Center);
        else View=Mix(1300,1379,Center,Show);
    }
    else
    {
        if (N<90) View=Mix(0,73,Left,Flight);
        else if (N<540) {View=Flight; Start=90; Stride=5;}
        else if (N<620) View=Mix(540,618,Right,{{-3.78,3.15,2.26},{1.44,3.17,2.47},68});
        else if (N<664) View=Wide;
        else if (N<751) View=Mix(688,751,Close,Center);
        else if (N<820) View=Mix(751,820,Center,Show);
        else if (N<865) View=Mix(820,864,Show,Solo);
        else if (N<936) View=Bins;
        else if (N<1019) View=Mix(950,1019,Latch,Center);
        else if (N<1066) View=Mix(1019,1065,Center,Show);
        else if (N<1127) View=Bins;
        else if (N<1260) View=Mix(1127,1202,Right,Stock);
        else View=Mix(1260,1364,Wide,{{-7.09,1.04,2.38},{0.,0.,1.64},78});
    }
    const auto Local=R->GetActorTransform();
    Lens->SetActorLocationAndRotation(Local.TransformPosition(View.Eye*100.),
        Local.TransformVectorNoScale(View.Aim-View.Eye).Rotation());
    Lens->GetCameraComponent()->SetFieldOfView(float(View.Fov));
    const bool Opening=Recovery ? N>=620 && N<1066 : N<95 || (N>=455 && N<635) || N>=1184;
    if (N>=0 && (N-Start)%Stride==0 && (!Reel || Opening)) Frame();
    return false;
}
