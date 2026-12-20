#include "AquilaOrbitStage.h"
#include "AquilaDeckRobot.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

// One physical selection volume, in the same coordinate space as the yard.
// Models are built in a 100-unit radius. No part tracks the player's eyes.
void AAquilaOrbitStage::Prop(int32 Kind,FVector At,double Radius,double Yaw,bool Active,FQuat Mount)
{
    using namespace AquilaOrbitArt;
    namespace Dock=AquilaDockArt;
    const double Unit=Radius*.01;
    const double T=GetWorld()->GetTimeSeconds();
    const FQuat Facing=Mount*FRotator(0.,Yaw,0.).Quaternion();
    auto Local=[&](FVector P){return At+Facing.RotateVector(P*Unit);};
    auto Body=[&](int32 Material,FVector P,FVector Size,FQuat Turn=FQuat::Identity)
    {
        Shape(Material,Local(P),Size*Unit,Facing*Turn);
    };
    auto Bar=[&](int32 Material,FVector A,FVector B,double Width)
    {
        Segment(Material,Local(A),Local(B),Width*Unit);
    };
    auto Point=[](double R,double Angle,double Z)
    {
        return FVector(R*FMath::Cos(Angle),R*FMath::Sin(Angle),Z);
    };
    auto Hoop=[&](int32 Material,FVector Origin,FQuat Tilt,double R,double Gauge,int32 Sides)
    {
        FVector A=Origin+Tilt.RotateVector({R,0.,0.});
        for (int32 I=1; I<=Sides; ++I)
        {
            const FVector B=Origin+Tilt.RotateVector(Point(R,I*UE_TWO_PI/Sides,0.));
            Bar(Material,A,B,Gauge);
            A=B;
        }
    };
    const int32 Cool=Active ? Blue : Ice;
    const int32 Warm=Active ? Amber : Alloy;
    const int32 Power=Active ? Mint : Ice;
    const int32 Lamp=Active ? White : Alloy;
    const FQuat Front=FRotator(90.,0.,0.).Quaternion();
    const FVector Center=FVector::ZeroVector;
    if (Kind>=Dock::Hull0 && Kind<Dock::Hull0+4)
    {
        // Bank the keel, exposing the hull's planform and a little of its stern.
        const FQuat Turn=Facing*FRotator(10.,70.,-19.).Quaternion();
        DrawHull(Kind-Dock::Hull0,At,Turn,Radius*1.54,true);
        if (Active) Hoop(Mint,{0.,0.,-44.},FQuat::Identity,72.,4.,16);
    }
    else if (Kind==Dock::Mill)
    {
        // Three counter-rotating crusher drums around a glowing feed tube.
        Body(Canopy,Center,{80.,80.,167.});
        for (int32 I=-1; I<=1; ++I)
        {
            const double Z=I*44.;
            const FQuat Spin(FVector::UpVector,Active ? T*(I ? 1.8 : -2.1) : I*.3);
            Hoop(Power,{0.,0.,Z-13.},Spin,51.,12.,8);
            Hoop(Alloy,{0.,0.,Z+8.},Spin,57.,16.,8);
            for (int32 J=0; J<4; ++J)
            {
                const FQuat Turn=Spin*FQuat(FVector::UpVector,J*.5*UE_PI);
                Body(Dark,Turn.RotateVector({63.,0.,Z}),{16.,39.,32.},Turn);
                Body(Power,Turn.RotateVector({72.,0.,Z}),{5.,24.,10.},Turn);
            }
        }
        Body(Lamp,{0.,0.,79.},{29.,29.,16.},FRotator(0.,T*55.,0.).Quaternion());
    }
    else if (Kind==Dock::Dish)
    {
        Body(Dark,{0.,0.,-71.},{58.,78.,20.});
        Body(Warm,{0.,0.,-57.},{53.,67.,9.});
        const FVector Foot(14.,0.,-19.);
        Bar(Alloy,{0.,0.,-59.},Foot,24.);
        const FQuat Tilt=FRotator(48.,Active ? 26.*FMath::Sin(T*.9) : 24.,0.).Quaternion();
        const FVector Axis=Tilt.GetUpVector();
        Hoop(Cool,Foot+Axis*32.,Tilt,77.,9.,14);
        Hoop(Alloy,Foot+Axis*10.,Tilt,42.,12.,10);
        for (int32 J=0; J<10; ++J)
        {
            const double A=J*UE_TWO_PI/10.;
            const FVector Mid=Foot+Tilt.RotateVector(Point(42.,A,10.));
            Bar(Dark,Foot,Mid,11.);
            Bar(Alloy,Mid,Foot+Tilt.RotateVector(Point(77.,A,32.)),8.);
        }
        Bar(Lamp,Foot,Foot+Axis*90.,7.);
        Body(Warm,Foot+Axis*90.,FVector(19.),Tilt);
    }
    else if (Kind==Dock::Crate || Kind==Dock::Vault)
    {
        const bool Treasure=Kind==Dock::Vault;
        const double W=Treasure ? 126. : 98.;
        Body(Dark,Center,{87.,W,80.});
        Body(Alloy,{0.,0.,33.},{94.,W+4.,27.});
        for (double S : {-1.,1.})
        {
            Body(Warm,{0.,S*(W*.5-13.),0.},{97.,13.,97.});
            Body(Alloy,{0.,0.,S*41.},{87.,W,6.});
        }
        if (Treasure)
        {
            Body(Amber,{0.,0.,18.},{96.,W+5.,5.});
            Body(Warm,{-50.,0.,12.},{12.,34.,34.},FRotator(0.,0.,45.).Quaternion());
            Body(Dark,{-57.,0.,10.},{5.,10.,22.});
        }
        else
        {
            for (double S : {-1.,1.}) Bar(Power,{-46.,-25.,-27.*S},{-46.,25.,27.*S},9.);
            Body(Power,{0.,0.,48.},{71.,16.,5.});
        }
    }
    else if (Kind==Dock::Fighter)
    {
        // Use the actual fighter and its seated pilot with the same transform.
        const FQuat Turn=Facing*FRotator(18.,67.,-36.).Quaternion();
        if (const auto* Mesh=Craft[DeltaFighter].Get())
        {
            const FBox Bounds=Mesh->GetBoundingBox();
            const double Size=Radius/FMath::Max(1.,Bounds.GetExtent().Size());
            const FTransform Pose(Turn,At-Turn.RotateVector(Bounds.GetCenter()*Size),FVector(Size));
            Place(DeltaFighter,Pose);
            Place(DeltaPilot,Pose);
        }
        else DrawHull(1,At,Turn,Radius*1.5,true);
        for (double S : {-1.,1.})
            Bar(Cool,{0.,-66.,S*12.-36.},{0.,-34.,S*12.-30.},6.);
    }
    else if (Kind==Dock::Magazine)
    {
        for (int32 I=-1; I<=1; ++I)
        {
            const double Y=I*41., Z=I ? -8. : 9.;
            Body(Alloy,{0.,Y,Z-18.},{32.,35.,95.});
            Body(Dark,{0.,Y,Z-54.},{38.,39.,9.});
            Body(Warm,{0.,Y,Z+25.},{31.,33.,29.});
            Body(Warm,{0.,Y,Z+46.},{20.,21.,18.});
            Body(Lamp,{0.,Y,Z+59.},{9.,10.,9.});
        }
        Body(Dark,{0.,0.,-20.},{37.,126.,32.});
        Body(Active ? Amber : Ice,{-20.,0.,-20.},{5.,117.,10.});
    }
    else if (Kind==Dock::Shield)
    {
        Body(Canopy,Center,{100.,142.,149.});
        Body(Shell,Center,{161.,177.,190.});
        const FVector Crown(-24.,0.,72.), Tip(-17.,0.,-81.);
        for (double S : {-1.,1.})
        {
            const FVector Shoulder(-21.,59.*S,46.), Knee(-31.,46.*S,-34.);
            Bar(Cool,Crown,Shoulder,13.);
            Bar(Cool,Shoulder,Knee,13.);
            Bar(Cool,Knee,Tip,13.);
            Bar(Lamp,{-53.,0.,-15.},{-46.,34.*S,19.},12.);
        }
    }
    else if (Kind==Dock::Wrench)
    {
        const FVector A(0.,-44.,-44.), B(0.,38.,38.);
        Bar(Alloy,A,B,26.);
        Bar(Warm,{-15.,-36.,-36.},{-15.,19.,19.},10.);
        Hoop(Alloy,A,Front,18.,12.,8);
        for (double S : {-1.,1.})
        {
            const FVector Stem=B+FVector(0.,S*23.-10.,-S*23.-10.);
            Bar(Alloy,B-FVector(0.,19.,19.),Stem,17.);
            Bar(Alloy,Stem,Stem+FVector(0.,26.,26.),17.);
        }
    }
    else if (Kind==Dock::Pod)
    {
        // Matched pressure capsules with a common loading collar.
        for (double S : {-1.,1.})
        {
            const double Y=S*31.;
            Body(Canopy,{0.,Y,0.},{58.,60.,155.});
            Body(Alloy,{0.,Y,0.},{49.,52.,93.});
            Body(Power,{-26.,Y,0.},{6.,13.,80.});
            for (double End : {-1.,1.}) Body(Dark,{0.,Y,End*45.},{54.,57.,11.});
        }
        Body(Dark,{0.,0.,0.},{62.,128.,20.});
        Body(Cool,{-33.,0.,0.},{6.,46.,11.});
    }
    else if (Kind==Dock::Gate)
    {
        Hoop(Alloy,Center,Front,81.,14.,12);
        Hoop(Power,Center,Front,66.,9.,16);
        for (int32 J=0; J<3; ++J)
        {
            const double A=T*.75+J*UE_TWO_PI/3.;
            Body(Dark,Front.RotateVector(Point(77.,A,0.)),{31.,36.,45.},Front*FQuat(FVector::UpVector,A));
            Body(Lamp,Front.RotateVector(Point(77.,A,24.)),FVector(13.));
        }
        for (double S : {-1.,1.}) Bar(Power,{0.,-22.,S*33.},{0.,27.,0.},15.);
    }
    else if (Kind==Dock::Orrery || Kind==Dock::Planetary)
    {
        const bool Sun=Kind==Dock::Orrery;
        Body(Canopy,Center,FVector(Sun ? 48. : 115.));
        if (Sun) Body(Warm,Center,FVector(39.),FRotator(0.,T*43.,41.).Quaternion());
        else Body(Shell,Center,FVector(120.));
        for (int32 I=0; I<2; ++I)
        {
            const FQuat Turn=FRotator(16.,0.,Sun && I ? -32. : 28.).Quaternion();
            const double R=I ? 84. : Sun ? 49. : 72.;
            Hoop(I ? Cool : Alloy,Center,Turn,R,I ? 5. : 8.,16);
            if (I || Sun)
                Body(I ? Lamp : Power,Turn.RotateVector(Point(R,I ? T*.73 : -T,0.)),FVector(I ? 17. : 23.));
        }
    }
    else if (Kind==Dock::Spiral)
    {
        const FQuat Turn=FRotator(33.,0.,-24.).Quaternion();
        Body(Lamp,Center,FVector(29.),Turn);
        for (int32 I=0; I<3; ++I)
            for (int32 J=0; J<11; ++J)
            {
                const double A=I*UE_TWO_PI/3.+J*.28-T*.39;
                Body(J<4 ? Warm : Cool,Turn.RotateVector(Point(13.+J*7.8,A,0.)),
                    FVector(15.-.7*J),Turn*FQuat(FVector::UpVector,A));
            }
    }
    else if (Kind==Dock::SurveyRobot)
    {
        const FQuat Ahead=FRotator(0.,180.,0.).Quaternion();
        AquilaDeckRobot::Draw([&](int32 Finish,FVector P,FVector Size,FQuat R)
        {
            Body(Finish,Ahead.RotateVector(P*86.)-FVector(0.,0.,73.),Size*86.,Ahead*R);
        },Active ? 0. : 17.,0.,false);
    }
    else if (Kind==Dock::Tower)
    {
        Body(Dark,{0.,0.,-54.},{66.,135.,17.});
        for (int32 I=-1; I<=1; ++I)
        {
            const double Y=I*42., H=I ? 70.+11.*I : 113.;
            Body(Alloy,{0.,Y,-49.+H*.5},{40.,35.,H});
            for (int32 J=0; J<3; ++J) Body(Cool,{-21.,Y,H-63.-16.*J},{4.,23.,8.});
            Body(Power,{0.,Y,H-47.},{42.,37.,9.});
        }
        Bar(Lamp,{0.,0.,65.},{0.,0.,94.},6.);
    }
    else if (Kind==Dock::Tug)
    {
        Body(Dark,Center,{80.,144.,47.});
        Body(Alloy,{0.,54.,12.},{69.,50.,72.});
        Body(Canopy,{0.,61.,30.},{80.,55.,43.});
        Body(Amber,{0.,-71.,0.},{66.,12.,35.});
        for (int32 I=0; I<3; ++I)
        {
            const double Y=I*31.-52.;
            Body(Alloy,{0.,Y,0.},{87.,27.,76.});
            Body(Warm,{0.,Y,3.},{91.,9.,81.});
        }
    }
    else if (Kind==Dock::Beacon)
    {
        const FQuat Spin=FRotator(0.,T*25.,0.).Quaternion();
        for (const FVector& Axis : {Spin.GetForwardVector(),Spin.GetRightVector(),Spin.GetUpVector()})
            Bar(Cool,-Axis*85.,Axis*85.,9.);
        Body(Lamp,Center,FVector(62.),FRotator(0.,T*45.,45.).Quaternion());
    }
    else if (Kind==Dock::Return)
    {
        Bar(Alloy,{0.,-68.,18.},{0.,46.,18.},21.);
        Bar(Alloy,{0.,46.,18.},{0.,58.,-36.},21.);
        Bar(Alloy,{0.,58.,-36.},{0.,3.,-36.},21.);
        for (double S : {-1.,1.}) Bar(Cool,{0.,-27.,18.+S*39.},{0.,-72.,18.},22.);
    }
    else if (Kind==Dock::Add || Kind==Dock::Minus)
    {
        const bool Gain=Kind==Dock::Add;
        Body(Dark,Center,{26.,143.,36.});
        Body(Gain ? Power : Warm,Center,{31.,135.,23.});
        if (Gain)
        {
            Body(Dark,Center,{26.,36.,143.});
            Body(Power,Center,{33.,23.,135.});
        }
    }
}
