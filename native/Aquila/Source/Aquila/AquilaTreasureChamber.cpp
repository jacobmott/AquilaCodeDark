#include "AquilaTreasureRoom.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void AAquilaTreasureRoom::BuildChamber()
{
    const FRotator Flat=FRotator::ZeroRotator;
    const FColor Cold(147,208,255), Warm(255,195,112);
    Part({-1.5,0,-.15},{15.24,14.24,.3},Deck);
    Part({-1.5,0,6.12},{15.24,14.24,.24},Spine);
    Part({-9.,0,3.},{.24,14.24,6.},Spine);
    Part({6.,0,3.},{.24,14.24,6.},Inset);

    // Deep shutters at the far end keep the silhouette behind the prize dark.
    Part({5.78,0,2.91},{.21,9.65,5.82},Graphite);
    for (int32 I=0; I<14; ++I)
        Part({5.65,0,.42+.376*I},{.12,9.33,.337},Inset,false);
    Part({-8.73,0,2.25},{.32,6.22,4.5},Graphite);
    Part({-8.48,0,4.66},{.5,6.39,.43},Trim,false);
    Part({-8.43,0,4.42},{.13,5.45,.04},Amber,false);
    for (double S : {-1.,1.})
    {
        Part({-1.5,7.*S,3.},{15.,.24,6.},Spine);
        Part({-8.51,1.32*S,2.13},{.18,2.56,4.26},Armor);
        Part({-8.39,1.32*S,2.13},{.11,2.21,3.72},Spine,false);
        Part({-8.31,.38*S,2.13},{.07,.27,3.82},Trim,false);
        Part({-8.26,.375*S,2.13},{.04,.056,1.75},Ice,false);
        Part({-8.39,2.87*S,2.15},{.48,.54,4.3},Bronze);
        for (int32 I=0; I<7; ++I)
            Part({-8.12,2.87*S,.78+.45*I},{.05,.39,.09},Inset,false,FRotator(0,0,S*31.));
        for (double Z : {.38,2.15,4.12})
            Part({-8.61,4.37*S,Z},{.54,2.18,.18},Trim,false);
        for (int32 I=0; I<5; ++I)
            Part({-8.55,(3.59+.39*I)*S,2.22},{.26,.26,4.16},I==3 ? Bronze : Graphite,false,Flat,CylinderShape);
        Part({5.44,4.75*S,2.89},{.49,.43,5.78},Trim);
        Part({5.16,4.75*S,2.92},{.08,.11,4.36},Window,false);
        for (int32 I=0; I<4; ++I)
            Part({5.11,4.75*S,1.03+1.16*I},{.04,.055,.73},Window,false);

        // The cargo runners sit flush. The visitor can cross either track to walk
        // around the control desk and reach both sides of the central pallet.
        for (double Y : {3.58,4.44})
        {
            Part({-1.5,Y*S,.006},{14.4,.21,.012},Inset,false);
            Part({-1.5,Y*S,.014},{14.39,.086,.013},Trim,false);
        }
        for (int32 I=0; I<26; ++I)
            Part({-8.36+.55*I,4.01*S,.008},{.035,.65,.016},Window,false);
        Part({-1.5,5.07*S,.006},{14.41,.044,.012},Window,false);
        for (int32 I=0; I<4; ++I)
        {
            const double X=-7.95+1.53*I;
            Part({X,1.83*S,.007},{1.44,.135,.014},Inset,false);
            Part({X,1.83*S,.019},{1.22,.044,.011},Amber,false);
        }

        // Recess the storage pallets. Only the shelf frames and main boxes need
        // collision. The upper vacancies reveal tie-downs and tension braces.
        for (double Z : {.17,2.04,3.91})
        {
            Part({-1.55,6.11*S,Z},{14.32,1.48,.23},Graphite);
            Part({-1.55,5.342*S,Z},{14.23,.074,.085},Bronze,false);
        }
        for (int32 Bay=0; Bay<=5; ++Bay)
        {
            const double X=-8.57+2.81*Bay;
            Part({X,5.57*S,2.18},{.206,.51,4.36},Trim);
            Part({X,5.29*S,2.166},{.092,.065,3.38},Inset,false);
            Part({X,5.25*S,3.48},{.055,.041,.55},Amber,false);
            Beam({X,5.60*S,4.22},{X,4.52*S,5.62},.29,.22,Trim,false);
            Beam({X,5.43*S,4.22},{X,4.45*S,5.49},.067,.048,Ice,false);
            Beam({X,4.52*S,5.62},{X,2.04*S,5.86},.29,.18,Graphite,false);
            if (Bay==5) continue;
            const double Mid=X+1.405;
            Beam({X,6.8*S,2.14},{X+2.81,6.8*S,3.82},.105,.13,Trim,false);
            Beam({X,6.8*S,3.82},{X+2.81,6.8*S,2.14},.105,.13,Trim,false);
            for (int32 Row=0; Row<2; ++Row)
            {
                const int32 Number=Bay+5*Row+(S>0 ? 11 : 1);
                if (Row && (Number%4==0 || Number==9)) continue;
                const double Z=1.04+1.87*Row;
                Part({Mid,6.15*S,Z},{2.41,1.19,1.48},Number%3 ? Spine : Armor);
                Part({Mid,5.53*S,Z},{2.22,.10,1.27},Inset,false);
                for (int32 I=-3; I<=3; ++I)
                    Part({Mid+.296*I,5.445*S,Z},{.222,.098,1.14},Number%3 ? Graphite : Bronze,false);
                for (double End : {-1.,1.})
                {
                    Part({Mid+1.153*End,5.431*S,Z},{.116,.215,1.48},Trim,false);
                    Part({Mid,5.46*S,Z+.662*End},{2.34,.145,.107},Trim,false);
                    Part({Mid+.747*End,5.364*S,Z},{.079,.103,1.27},Bronze,false);
                    Part({Mid+.747*End,5.294*S,Z+.42},{.086,.044,.08},Number%4 ? Window : Amber,false);
                }
                Part({Mid,5.354*S,Z},{.72,.117,.4},Window,false);
                const auto NumberPlate=FString::Printf(TEXT("%02d"),Number);
                Sign(*NumberPlate,{Mid,5.273*S,Z},.25,Cold,-90.*S);
            }
        }
        Part({-1.5,4.45*S,5.62},{14.77,.31,.33},Trim,false);
        Part({-1.5,4.44*S,5.425},{14.71,.077,.059},Ice,false);
        Part({-1.5,2.03*S,5.78},{14.68,.43,.43},Graphite,false);
        Part({-1.5,2.03*S,5.51},{14.71,.64,.11},Bronze,false);
        for (int32 I=0; I<8; ++I)
            Part({-7.80+1.80*I,1.69*S,5.64},{1.41,.05,.043},Amber,false);
        Lamp({-4.46,4.4*S,4.46},Cold,820,8.1f);
        Lamp({2.72,4.54*S,4.72},Cold,380,7.4f);
    }

    // Rail-mounted hoist parked over the receiving station.
    Part({0,0,5.23},{1.07,5.55,.32},Trim,false);
    Part({0,0,4.94},{1.23,2.42,.3},Graphite,false);
    Part({0,0,4.76},{.81,1.94,.074},Star,false);
    for (double S : {-1.,1.})
    {
        Part({0,2.05*S,5.28},{1.48,.87,.43},Bronze,false);
        Part({-.755,2.05*S,5.285},{.05,.72,.17},Inset,false);
        Part({-.79,2.05*S,5.285},{.03,.27,.047},Amber,false);
        Part({0,1.4*S,4.99},{.32,.32,.56},Trim,false,FRotator(0,0,90),CylinderShape);
    }
    Lamp({0,0,4.55},FColor(247,229,203),670,7.5f);
    Lamp({-6.64,0,3.7},Warm,510,6.5f);

    // Padded receiving pallet. A dark recess and a cool rim separate it from
    // the colored seal, so an empty stand remains easy to recognize.
    Part({0,0,.09},{1.62,2.32,.18},Graphite);
    Part({0,0,.33},{1.34,2.04,.34},Spine);
    Part({0,0,.54},{1.57,2.25,.12},Trim);
    Part({0,0,.596},{1.38,2.08,.012},Window,false);
    for (double S : {-1.,1.})
    {
        Part({.677*S,0,.32},{.045,1.86,.17},Window,false);
        Part({.706*S,0,.32},{.025,1.45,.024},Trim,false);
        Part({0,1.022*S,.33},{1.06,.042,.146},Window,false);
        Part({0,1.05*S,.33},{.8,.023,.026},Window,false);
        for (double End : {-1.,1.})
            Part({.67*S,.975*End,.34},{.21,.21,.34},Bronze,false);
    }

    // Isolate the two sets of colored inlays from the ship's shared materials.
    CrateRoot=BridgeFrame(RootComponent,{0,0,.60});
    CrateLid=BridgeFrame(CrateRoot,{.49,0,.735});
    Stripe=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Foundation/M_Glow.M_Glow")),this);
    auto Inlays=[this](USceneComponent* Parent)
    {
        auto* Strips=NewObject<UInstancedStaticMeshComponent>(this);
        Strips->SetupAttachment(Parent);
        Strips->SetMobility(EComponentMobility::Movable);
        Strips->SetStaticMesh(Cube.Get());
        Strips->SetMaterial(0,Stripe);
        Strips->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Strips->SetCastShadow(false);
        Strips->RegisterComponent();
        return [Strips](FVector Center,FVector Size,FRotator Turn=FRotator::ZeroRotator)
        {
            Strips->AddInstance(FTransform(Turn,Center*100.,Size));
        };
    };
    auto Seal=Inlays(CrateRoot);
    auto Cap=Inlays(CrateLid);
    auto Shell=[this](FVector Center,FVector Size,EFinish Finish)
    {
        Part(Center,Size,Finish,false,FRotator::ZeroRotator,BoxShape,CrateRoot);
    };
    auto Lid=[this](FVector Center,FVector Size,EFinish Finish)
    {
        Part(Center,Size,Finish,false,FRotator::ZeroRotator,BoxShape,CrateLid);
    };
    Shell({0,0,.09},{1.11,1.68,.175},Graphite);
    Shell({0,0,.436},{.996,1.60,.537},Inset);
    Shell({0,0,.693},{1.056,1.649,.073},Trim);
    Shell({0,0,.724},{.94,1.515,.022},Window);
    Seal({0,0,.737},{.80,1.33,.012});
    Lid({-.49,0,.137},{1.047,1.66,.257},Spine);
    Lid({-.49,0,.267},{.88,1.61,.127},Armor);
    Lid({-.49,0,.002},{.896,1.47,.032},Window);
    Cap({-.49,0,-.016},{.024,1.2,.011});
    for (double S : {-1.,1.})
    {
        // Edge bands, cooling fins, inset carrying handles and two hinge knuckles.
        Shell({.51*S,0,.414},{.063,1.53,.425},Armor);
        Shell({.549*S,0,.433},{.02,1.415,.276},Graphite);
        Seal({.566*S,0,.44},{.019,1.275,.094});
        Shell({0,.808*S,.404},{.88,.062,.41},Spine);
        Shell({0,.85*S,.461},{.63,.047,.204},Window);
        Shell({0,.891*S,.47},{.52,.048,.064},Trim);
        Seal({0,.85*S,.26},{.64,.037,.039});
        for (double End : {-1.,1.})
        {
            Shell({.479*End,.769*S,.389},{.173,.194,.588},Bronze);
            Shell({.479*End,.769*S,.107},{.212,.232,.177},Trim);
            Shell({.479*End,.769*S,.631},{.212,.232,.129},Trim);
            Shell({.562*End,.772*S,.404},{.039,.111,.28},Inset);
            Seal({.587*End,.772*S,.463},{.016,.073,.101});
            for (int32 I=0; I<3; ++I)
                Shell({.552*End,(.27+.102*I)*S,.245},{.022,.057,.064},Window);
        }
        Part({.488,.575*S,.735},{.133,.133,.33},Bronze,false,FRotator(0,0,90),CylinderShape,CrateRoot);
        Shell({-.561,.588*S,.489},{.078,.128,.448},Trim);
        Shell({-.611,.588*S,.526},{.045,.16,.163},Bronze);
        Lid({-.49,.588*S,.326},{.913,.151,.068},Trim);
        Lid({-.976,.588*S,.151},{.111,.156,.266},Trim);
        Cap({-.499,.588*S,.365},{.628,.053,.017});
        Cap({-1.02,.277*S,.126},{.024,.415,.049});
        Lid({-.49,.818*S,.152},{.981,.069,.231},Trim);
        Cap({-.49,.861*S,.125},{.73,.028,.047});
        Lid({-.49,.643*S,-.012},{.785,.053,.043},Bronze);
        Cap({-.49,.532*S,-.019},{.539,.034,.021});
    }
    // A physical diamond-shaped latch splits at the lid seam.
    Lock=BridgeFrame(CrateRoot,{-.59,0,.447});
    Part({0,0,0},{.084,.357,.357},Bronze,false,FRotator(0,0,45),BoxShape,Lock);
    Part({-.048,0,0},{.022,.296,.296},Window,false,FRotator(0,0,45),BoxShape,Lock);
    Inlays(Lock)({-.066,0,0},{.017,.197,.197},FRotator(0,0,45));
    Part({-.081,0,0},{.018,.116,.116},Graphite,false,FRotator(0,0,45),BoxShape,Lock);
    Lid({-1.016,0,.108},{.064,.226,.18},Bronze);
    Cap({-1.058,0,.104},{.023,.121,.04});
    PrizeLight=NewObject<UPointLightComponent>(this);
    PrizeLight->SetupAttachment(CrateRoot);
    PrizeLight->SetRelativeLocation(FVector(-17.,0.,92.));
    PrizeLight->SetMobility(EComponentMobility::Movable);
    PrizeLight->SetIntensityUnits(ELightUnits::Lumens);
    PrizeLight->SetLightColor(FLinearColor(Warm));
    PrizeLight->SetAttenuationRadius(265.f);
    PrizeLight->SetCastShadows(false);
    PrizeLight->RegisterComponent();
    PoseCrate(-1,0.f);
}

void AAquilaTreasureRoom::PoseCrate(int32 Grade,float Fraction)
{
    if (!CrateRoot) return;
    const bool Present=Grade>=0;
    if (CrateRoot->IsVisible()!=Present) CrateRoot->SetVisibility(Present,true);
    const double T=Present ? Fraction : 0.;
    const double Unlock=FMath::SmoothStep(0.,.17,T);
    const double Snap=FMath::SmoothStep(.145,.356,T);
    const double Settle=FMath::SmoothStep(.356,.525,T);
    const double Kick=FMath::Sin(UE_DOUBLE_PI*Snap);
    const double Charge=FMath::Sin(UE_DOUBLE_PI*FMath::SmoothStep(.08,.49,T));
    Lock->SetRelativeLocationAndRotation(FVector(-59.-9.*Unlock,0.,44.7-12.*Unlock),FRotator(0.,0.,135.*Unlock));
    CrateRoot->SetRelativeLocation({-Kick*3.,FMath::Sin(T*103.)*Unlock*(1.-Snap)*1.35,60.+6.*Kick});
    CrateLid->SetRelativeRotation(FRotator(-138.*Snap+15.*Settle,0.,0.));
    const FLinearColor Hue(Tint(Grade));
    Stripe->SetVectorParameterValue(TEXT("Color"),Hue);
    Stripe->SetScalarParameterValue(TEXT("Glow"),float(1.46+7.1*Charge-.78*Snap));
    PrizeLight->SetLightColor(Hue);
    PrizeLight->SetIntensity(float(430.*Snap+(2200.+Grade*720.)*Charge*Charge));
}
