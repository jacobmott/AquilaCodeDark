// The miniature is built on the same instanced stage as the yard. X points away
// from the viewer, Y across the deck. No geometry here changes a mission order.
void AAquilaAtlas::DrawKestrelTable()
{
    using namespace AquilaOrbitArt;
    const auto& K=Kestrel;
    const bool Still=AquilaInspection::ReducedMotion();
    const double Sec=Still ? 0. : K.Clock;
    const bool Ready=K.Ready();
    const bool Guiding=K.Held || K.Hover==3 || (K.Job<0 && K.Hover==2);
    const bool Fitting=!K.Held && (K.Hover==4 || K.Hover==5 || K.Hover==8);
    const int32 Carbon=AquilaOrbitArt::Slate;
    const int32 Ochre=Sapwood;
    const FColor Chalk(232,248,255),Sea(115,255,238),Sun(255,204,108);
    const FQuat Front=FRotator(0.,180.,0.).Quaternion();
    const FQuat Lip=FRotator(34.,180.,0.).Quaternion();
    const FQuat FloorType=FRotator(90.,180.,0.).Quaternion();
    const FQuat AlongY=FRotator(0.,0.,90.).Quaternion();
    const FQuat AlongX=FRotator(90.,0.,0.).Quaternion();
    const auto Box=[&](int32 Mat,FVector At,FVector Size,FQuat Q=FQuat::Identity)
    {
        Stage->Shape(Mat,At,Size,Q);
    };
    const auto Brace=[&](int32 Mat,FVector A,FVector B,double Width)
    {
        Stage->Segment(Mat,A,B,Width);
    };
    // Crossing chords give a low-sided drum without creating a mesh or component for each axle.
    const auto Drum=[&](int32 Mat,FVector At,double R,double Depth,FQuat Q=FQuat::Identity)
    {
        for (int32 I=0;I<5;++I)
            Box(Mat,At,{1.9*R,.618*R,Depth},Q*FQuat(FVector::UpVector,I*UE_DOUBLE_PI/5.));
    };
    const auto Loop=[&](int32 Mat,FVector At,double RX,double RY,double Width,FQuat Q=FQuat::Identity,int32 Count=20)
    {
        FVector P=At+Q.RotateVector({RX,0.,0.});
        for (int32 I=1;I<=Count;++I)
        {
            const double A=I*UE_TWO_PI/Count;
            const FVector NextP=At+Q.RotateVector({RX*FMath::Cos(A),RY*FMath::Sin(A),0.});
            Brace(Mat,P,NextP,Width);
            P=NextP;
        }
    };
    const auto LogPiece=[&](FVector P,double Span)
    {
        Drum(Bark,P,.172,Span,AlongY);
        for (double S : {-1.,1.}) Drum(Sapwood,P+FVector(0.,S*Span*.5,0.),.139,.024,AlongY);
    };

    const FVector Truck=AquilaTimberDeck::Harvester+K.LoggerOffset;
    const FVector Ship=AquilaTimberDeck::Lander+K.ShipOffset;
    const FVector Mount=AquilaTimberDeck::Roof+K.ShipOffset;
    if (!K.Afield)
    {
        // Clipped corners leave the sky visible all around the workbench.
        const auto FloorSlab=[&](int32 Mat,double Z,double H,double Extra)
        {
            Box(Mat,{0.,0.,Z},{11.48+Extra,12.9,H});
            Box(Mat,{0.,0.,Z},{6.3,18.08+Extra,H});
            for (double X : {-1.,1.}) for (double Y : {-1.,1.})
                Box(Mat,{3.09*X,6.39*Y,Z},{3.66,3.84+Extra,H},FRotator(0.,-45.*X*Y,0.).Quaternion());
        };
        FloorSlab(Carbon,-.55,.62,.02);
        FloorSlab(Alloy,-.25,.09,.15);
        FloorSlab(Dark,-.114,.228,0.);
        for (int32 I=-6;I<=6;++I)
        {
            Box(Steel,{-5.77,double(I),-.5},{.15,.9,.34});
            if (I%3==0) Box(Ice,{-5.862,double(I),-.45},{.03,.57,.049});
        }
        for (double S : {-1.,1.})
        {
            for (double X : {-2.21,0.,2.21})
            {
                Box(Carbon,{X,8.65*S,.026},{.77,.29,.064});
                Box(Pearl,{X,8.65*S,.069},{.48,.075,.03});
            }
            for (int32 I=0;I<5;++I)
                Box(Ochre,{-4.80+.405*I,S*(6.96+.405*I),.022},{.079,.29,.043},FRotator(0.,45.*S,0.).Quaternion());
        }
        // Tree line behind the working side. Boughs taper in four tiers.
        const FVector Grove[]={{2.6,-7.7,.76},{3.74,-6.8,1.12},{4.21,-5.66,.82},{4.58,-4.45,1.04},
            {3.74,-3.48,.68},{4.6,-2.48,.92},{3.99,-1.43,.61},{.94,-7.45,.66},
            {-.7,-7.77,.49},{3.1,-2.22,.46},{4.44,-.71,.46},{2.28,-5.72,.79}};
        for (const FVector& Tree : Grove)
        {
            const FVector Root(Tree.X,Tree.Y,.02);
            const double H=Tree.Z;
            Box(Bark,Root+FVector(0.,0.,.68*H),FVector(.19,.19,1.36)*H);
            for (int32 I=0;I<4;++I)
            {
                const double R=(.77-I*.158)*H;
                const FVector Limb=Root+FVector(0.,0.,(1.03+.575*I)*H);
                const double Phase=Tree.X+.41*I;
                for (int32 J=0;J<4;++J)
                {
                    const double A=Phase+J*UE_HALF_PI;
                    const FVector Tip=Limb+FVector(0.,0.,.57*H);
                    const FVector Edge=Limb+FVector(R*FMath::Cos(A),R*FMath::Sin(A),-.28*H);
                    Brace((J+I)%3 ? Pine : Leaf,Tip,Edge,R*.64);
                }
            }
            for (int32 J=0;J<5;++J)
            {
                const double A=J*2.4+H;
                const double Size=(.14+.22*FMath::Abs(FMath::Sin(A)))*H;
                Box(J%2 ? Steel : Pine,Root+FVector(.76*FMath::Cos(A),.76*FMath::Sin(A),.06),
                    FVector(1.,.86,.83)*Size,FRotator(23.,A*50.,18.).Quaternion());
            }
        }
        const auto Pad=[&](FVector P,double Radius,int32 Id)
        {
            const bool Hot=K.Hover==Id || (Id==1 && Fitting);
            const int32 Marker=Hot ? (Fitting ? Amber : Pearl) : Guiding || K.Job==Id ? Mint : Steel;
            Loop(Marker,P+FVector(0.,0.,.074),Radius,Radius,Hot ? .082 : .046,FQuat::Identity,32);
            for (int32 I=0;I<24;++I)
            {
                const double A=UE_TWO_PI*I/24.;
                const double R=Radius+.135;
                const bool Big=I%3==0;
                Box(Big ? (Hot || Guiding ? Marker : Ochre) : Alloy,P+FVector(R*FMath::Cos(A),R*FMath::Sin(A),.038),
                    {Big ? .156 : .066,Radius*.109,.042},FQuat(FVector::UpVector,A));
            }
        };
        Pad(Truck,2.14,0);
        Pad(Ship,3.42,1);
    }

    // Six-wheel logging rig, exposed wood and saw blade.
    Box(Carbon,Truck+FVector(0.,0.,.73),{1.89,3.49,.58});
    Box(Ochre,Truck+FVector(0.,0.,1.11),{2.05,3.46,.48});
    Box(Ochre,Truck+FVector(0.,-.65,1.75),{1.8,1.59,1.28});
    Box(Carbon,Truck+FVector(0.,-.65,1.96),{1.86,1.64,.73});
    Box(Dark,Truck+FVector(-.94,-.65,1.98),{.036,1.45,.55});
    Box(Ochre,Truck+FVector(0.,-.65,2.41),{2.04,1.85,.21});
    Box(Carbon,Truck+FVector(-1.029,-.65,1.36),{.062,1.85,.37});
    WriteAt(Truck+FVector(-1.072,-.65,1.36),Front,TEXT("LOGGER"),.332,Chalk,true);
    for (double S : {-1.,1.})
    {
        Box(K.Hover==0 ? Pearl : Guiding ? Mint : Amber,Truck+FVector(S*.79,-1.,2.59),{.14,.27,.137});
        Box(Steel,Truck+FVector(S*.79,1.56,1.72),{.14,.14,1.05});
        if (!K.Afield) LogPiece(Truck+FVector(S*.28,.865,1.54),1.59);
        for (double Y : {-1.17,0.,1.17})
        {
            const FVector Hub=Truck+FVector(S*1.011,Y,.581);
            Drum(Carbon,Hub,.529,.54,AlongX);
            for (int32 I=0;I<12;++I)
            {
                const double A=I*UE_TWO_PI/12.+K.LoggerOffset.Y/.529;
                Box(Dark,Hub+FVector(0.,.513*FMath::Cos(A),.513*FMath::Sin(A)),{.59,.106,.17},FQuat(FVector::ForwardVector,A));
            }
            Drum(Steel,Hub+FVector(S*.29,0.,0.),.344,.052,AlongX);
            Drum(Ochre,Hub+FVector(S*.346,0.,0.),.27,.077,AlongX);
            Drum(Carbon,Hub+FVector(S*.394,0.,0.),.127,.09,AlongX);
        }
    }
    const FVector Saw=Truck+FVector(.13,-2.85,1.20);
    Brace(Ochre,Truck+FVector(0.,-1.57,.96),Saw,.35);
    Drum(Alloy,Saw,.586,.099);
    for (int32 I=0;I<14;++I)
    {
        const double A=I*UE_TWO_PI/14.+(K.Afield ? 8.*Sec : 0.);
        Box(Steel,Saw+FVector(.609*FMath::Cos(A),.609*FMath::Sin(A),0.),{.143,.122,.11},FQuat(FVector::UpVector,A+.32));
    }
    Drum(Ochre,Saw+FVector(0.,0.,.086),.151,.1);

    // Kestrel's ramp faces the observer. The two load stakes are separate from the
    // clamps on the bridge roof. Only the last two logs need the extended bays.
    if (!K.Wreck)
    {
        const int32 RunningLights=Fitting ? Amber : K.Hover==1 ? White : Guiding ? Mint : Pearl;
        Box(Dark,Ship+FVector(.16,0.,1.27),{4.1,3.36,2.12});
        Box(Alloy,Ship+FVector(.24,0.,2.13),{4.35,3.68,1.29});
        Box(Steel,Ship+FVector(.22,0.,2.67),{3.43,2.74,.4});
        Box(Carbon,Ship+FVector(.74,0.,2.92),{2.08,2.05,.55});
        Box(Dark,Ship+FVector(.065,0.,2.99),{.87,2.13,.45});
        Box(Ice,Ship+FVector(-.38,0.,3.01),{.052,1.86,.15});
        Box(Carbon,Ship+FVector(-1.995,0.,1.31),{.165,2.66,1.95});
        Box(Dark,Ship+FVector(-2.066,0.,2.266),{.284,2.70,.356});
        WriteAt(Ship+FVector(-2.224,0.,2.26),Front,TEXT("KESTREL"),.365,Chalk,true);
        // Drop the ramp on touchdown. Extend its hinge past the cargo stakes
        // before raising it. Open treads leave the logs visible in flight.
        const double Touch=K.Afield ? 1.-FMath::SmoothStep(.68,1.19,K.Elapsed) : 0.;
        const double Lift=K.Afield ? FMath::SmoothStep(12.91,13.48,K.Elapsed) : 0.;
        const double ClosedAmount=Touch+Lift;
        const FQuat Slope=FRotator(10.-100.*FMath::SmoothStep(.23,1.,ClosedAmount),0.,0.).Quaternion();
        const double RailLength=2.14-.474*ClosedAmount;
        const FVector Hinge=Ship+FVector(-2.089-.648*FMath::SmoothStep(0.,.27,ClosedAmount),0.,.439);
        const FVector Foot=Hinge+Slope.RotateVector({-.5*RailLength,0.,0.});
        for (int32 J=-3;J<=3;++J)
            Box(Steel,Foot+Slope.RotateVector({.141*J*RailLength,0.,.026}),{.12,1.98,.107},Slope);
        Box(Steel,Ship+FVector(-2.24,0.,.536),{.64,2.02,.103});
        for (int32 J=0;J<FMath::Min(K.Load,3);++J)
            LogPiece(Ship+FVector(-2.25,0.,.77+.381*J),1.85);
        for (double S : {-1.,1.})
        {
            Box(Sapwood,Ship+FVector(-2.465,S*.72,1.12),{.1,.107,1.22});
            Brace(Dark,Hinge+FVector(0.,S*1.033,0.),Ship+FVector(-1.966,S*1.033,.439),.142);
            Box(Dark,Foot+Slope.RotateVector({0.,S*1.014,0.}),{RailLength,.39,.17},Slope);
            Box(Ochre,Foot+Slope.RotateVector({0.,S*1.029,.101}),{RailLength,.156,.055},Slope);
            Box(Alloy,Ship+FVector(-1.81,S*1.54,1.33),{.51,.54,1.99});
            Box(Ochre,Ship+FVector(-2.085,S*1.54,1.32),{.065,.36,1.42});
            Box(Amber,Ship+FVector(-1.28,S*.23,2.796),{1.13,.206,.048});
            Box(Amber,Ship+FVector(-1.957,S*.23,2.625),{.052,.206,.291});
            Box(RunningLights,Ship+FVector(-2.103,S*1.139,1.33),{.054,.062,1.41});
            Box(Carbon,Ship+FVector(-1.,S*1.54,.24),{1.08,.78,.45});
            Box(Steel,Ship+FVector(.22,S*2.02,1.34),{3.47,1.39,.64});
            Box(Carbon,Ship+FVector(1.13,S*2.35,.36),{1.1,.9,.6});
            const FVector Pod=Ship+FVector(.17,S*2.38,1.57);
            Box(Dark,Pod,{3.1,1.15,1.64});
            Box(Ochre,Pod+FVector(-.02,0.,.37),{3.03,1.22,1.18});
            Box(Carbon,Pod+FVector(-1.522,0.,.08),{.22,.88,1.05});
            Box(RunningLights,Pod+FVector(-1.654,0.,-.244),{.085,.68,.073});
            Box(Alloy,Pod+FVector(.07,0.,.96),{1.48,.9,.13});
            for (int32 J=0;J<5;++J)
            {
                Box(Dark,Pod+FVector(-.28+J*.19,0.,1.04),{.105,.59,.045});
                Box(Steel,Pod+FVector(-1.654,0.,.016+J*.127),{.09,.74,.055});
            }
            for (double X : {-.9,.9})
            {
                Drum(Steel,Pod+FVector(X,0.,-.87),.51,.47);
                Drum(Carbon,Pod+FVector(X,0.,-1.16),.416,.28);
                Loop(Mint,Pod+FVector(X,0.,-1.244),.409,.409,.051,FQuat::Identity,12);
                if (K.Afield)
                {
                    const double Flare=1.-FMath::SmoothStep(.86,1.19,K.Elapsed)+FMath::SmoothStep(13.,13.38,K.Elapsed);
                    const FVector Nozzle=Pod+FVector(X,0.,-1.27);
                    const double Jet=FMath::Min(.217+FMath::Max(K.ShipOffset.Z,0.),2.61+.16*FMath::Sin(Sec*18.+X))*Flare;
                    if (Jet>.035)
                    {
                        Brace(Ice,Nozzle,Nozzle-FVector(0.,0.,Jet),.23);
                        Brace(Mint,Nozzle,Nozzle-FVector(0.,0.,Jet*.61),.328);
                        Brace(Pearl,Nozzle,Nozzle-FVector(0.,0.,Jet*.29),.416);
                    }
                }
            }
            const FQuat Fin(FVector::RightVector,.33);
            Box(Alloy,Ship+FVector(1.91,S*1.48,2.85),{1.03,.22,1.42},Fin);
            Box(Ochre,Ship+FVector(2.1,S*1.48,3.4),{.96,.25,.26},Fin);
        }
        Box(Steel,Mount+FVector(0.,0.,-.074),{1.29,2.16,.104});
        const bool Open=K.Gear<0 || K.Fit[K.Gear]<.91 || (Fitting && K.Hover!=8 && K.Hover-4!=K.Gear);
        for (double S : {-1.,1.}) for (double X : {-.52,.52})
        {
            const double Offset=Fitting ? .078*(1.+FMath::Sin(Sec*4.)) : 0.;
            const FVector Jaw=Mount+FVector(X,S*((Open ? 1.235 : 1.057)+Offset),.063+Offset);
            Box(Ochre,Jaw,{.33,.19,.282});
            Box(Fitting ? Pearl : Open ? Amber : Mint,Jaw+FVector(0.,-S*.148,.166),{.32,.48,.06});
        }

        // The selected cartridge travels up while the replaced one returns on a separate arc.
        for (int32 I=0;I<2;++I)
        {
            if (K.Afield && I!=K.Gear) continue;
            const double U=FMath::SmoothStep(0.,1.,K.Fit[I]);
            const double Arc=FMath::Sin(UE_DOUBLE_PI*U);
            const bool Hot=Fitting && K.Hover==4+I;
            FVector Cartridge=FMath::Lerp(AquilaTimberDeck::Cradles[I],Mount,U);
            Cartridge+=FVector(0.,(I ? 1.42 : -1.42)*Arc,1.95*Arc);
            Cartridge.Z+=(1.-U)*((Still ? 0. : .068*FMath::Sin(2.84*Sec+I))+(Hot ? .115 : 0.));
            const FQuat Tilt=FRotator(18.*(1.-U),0.,0.).Quaternion();
            const auto Module=[&](int32 Mat,FVector Local,FVector D,double Cant=0.)
            {
                Box(Mat,Cartridge+Tilt.RotateVector(Local),D,Tilt*FQuat(FVector::ForwardVector,Cant));
            };
            Module(Dark,{0.,0.,0.},{1.02,1.93,.16});
            if (I)
            {
                for (double S : {-1.,1.})
                {
                    Module(Ochre,{0.,S*.82,.28},{1.04,.158,.64});
                    for (int32 J=-1;J<=1;++J)
                        Module(Hot ? Pearl : Amber,{J*.33,S*.82,.601},{.2,.17,.049});
                }
                for (int32 J=0;J<4;++J) Module(Ochre,{.38-.25*J,0.,.12},{.14,1.61,.081});
            }
            else
            {
                for (double S : {-1.,1.})
                {
                    Module(Steel,{0.,S*.53,.21},{1.06,.84,.39},-S*.18);
                    Module(Alloy,{0.,S*.45,.385},{.94,.69,.15},-S*.18);
                    Module(Hot ? Pearl : Mint,{-.54,S*.45,.254},{.071,.445,.075},-S*.18);
                }
                Module(Carbon,{0.,0.,.32},{1.15,.33,.37});
                Module(Hot ? White : Mint,{0.,0.,.519},{.85,.106,.039});
            }
        }

        // Shoulder plates travel over the engine pods and settle on the last beat.
        if (K.Expand[0]>.001)
        {
            const double U=FMath::SmoothStep(0.,.83,K.Expand[0]);
            const int32 Seam=K.Expand[0]>.65 && K.Expand[0]<.97 && !Still ? White : Ice;
            const double Seat=.075*FMath::Sin(UE_DOUBLE_PI*FMath::SmoothStep(.83,1.,K.Expand[0]));
            for (double S : {-1.,1.})
            {
                const FVector Shoulder=Ship+FVector(0.,S*(.66+1.78*U),2.46*(1.-U)-Seat);
                const FVector Scale(.42+.58*U,.23+.77*U,.43+.57*U);
                const FQuat Q(FVector::ForwardVector,-S*.23*FMath::Sin(UE_DOUBLE_PI*U));
                const auto Plate=[&](int32 Mat,FVector P,FVector D)
                {
                    Box(Mat,Shoulder+Q.RotateVector(P*Scale),D*Scale,Q);
                };
                Plate(Dark,{.14,0.,2.7},{3.76,1.89,.33});
                Plate(Dark,{.1,S*.82,1.77},{3.69,.42,1.98});
                Plate(Carbon,{-1.765,0.,1.89},{.34,1.87,2.02});
                for (int32 J=0;J<3;++J)
                {
                    const double X=1.39-1.24*J;
                    Plate(Steel,{X,0.,2.88},{1.16,1.89,.47});
                    Plate(Dark,{X,S*.838,2.43},{1.16,.47,1.07});
                    Plate(Seam,{X,S*.57,3.12},{.81,.085,.033});
                    const double Z=1.3+.584*J;
                    Plate(J==2 ? Steel : Dark,{-1.955,0.,Z},{.32,1.84,.536});
                    for (double B : {-1.,1.})
                    {
                        Plate(Alloy,{X,B*.34,3.125},{.094,.094,.044});
                        Plate(Alloy,{-2.13,B*.75,Z},{.055,.113,.113});
                        const FVector A=Shoulder+Q.RotateVector(FVector(-2.15,0.,Z-.111)*Scale);
                        const FVector End=Shoulder+Q.RotateVector(FVector(-2.15,B*.61,Z+.111)*Scale);
                        Brace(J==2 ? Pearl : Seam,A,End,.085*Scale.Y);
                    }
                }
            }
        }
        // Extra log cradles slide sideways, then raise their stakes.
        if (K.Expand[1]>.001)
        {
            const double U=FMath::SmoothStep(0.,.85,K.Expand[1]);
            const FVector Scale(1.,FMath::Max(.005,U),.27+.73*FMath::SmoothStep(.39,1.,K.Expand[1]));
            for (double S : {-1.,1.})
            {
                const FVector Bay=Mount+FVector(0.,S*(.83+1.06*U),0.);
                const auto RailPart=[&](int32 Mat,FVector P,FVector D){ Box(Mat,Bay+P*Scale,D*Scale); };
                RailPart(Dark,{0.,0.,-.055},{1.49,1.95,.24});
                for (double X : {-.7,.7})
                {
                    RailPart(Ochre,{X,0.,.052},{.122,2.02,.24});
                    RailPart(Amber,{X*1.102,0.,.048},{.032,1.48,.056});
                    RailPart(Ochre,{X,S*.928,.55},{.212,.176,1.24});
                    RailPart(Carbon,{X,S*.928,1.09},{.244,.205,.24});
                    RailPart(Amber,{X,S*.928,1.22},{.202,.186,.07});
                    Brace(Steel,Bay+FVector(X,S*.46,.12)*Scale,Bay+FVector(X,S*.928,.68)*Scale,.093*Scale.Y);
                }
                for (int32 J=-2;J<=2;++J)
                    RailPart(Steel,{J*.213,0.,.083},{.112,1.72,.069});
                for (double Z : {.49,1.008}) RailPart(Ochre,{0.,S*.928,Z},{1.49,.14,.15});
                if (K.Load>=(S<0. ? 4 : 5)) LogPiece(Bay+FVector(0.,0.,.292),1.55);
            }
        }
    }

    if (!K.Afield)
    {
        // Returning the guard and committing the mission always use separate hardware.
        const FVector BasePlate(-4.52,-3.94,0.);
        const int32 Signal=Ready ? (K.Hover==6 ? White : Amber) : Steel;
        Box(Steel,BasePlate+FVector(0.,0.,.168),{1.96,3.5,.334});
        Box(Carbon,BasePlate+FVector(.16,0.,.341),{1.18,2.46,.088});
        const FVector SwitchFace=BasePlate+FVector(-.975,0.,.31);
        Box(Carbon,SwitchFace,{.22,3.32,.585},Lip);
        WriteAt(SwitchFace+.153*Lip.GetForwardVector(),Lip,Ready ? TEXT("LAUNCH") : TEXT("LOCKED"),
            .462,Ready ? Sun : FColor(150,175,197),true);
        const double Angle=FMath::Lerp(-.42,1.13,K.Pull);
        const FVector Grip=BasePlate+FVector(-.055-.604*FMath::Sin(Angle),0.,.716+.604*FMath::Cos(Angle));
        for (double S : {-1.,1.})
        {
            Box(Signal,BasePlate+FVector(.08,S*1.52,.355),{1.22,.078,.057});
            for (int32 J=0;J<4;++J)
                Box(Signal,BasePlate+FVector(-.327+J*.26,S*1.302,.357),{.102,.226,.045},FQuat(FVector::UpVector,S*.47));
            if (!Ready) continue;
            Box(Dark,BasePlate+FVector(-.055,S*.73,.574),{1.067,.33,.53});
            Drum(Steel,BasePlate+FVector(-.055,S*.91,.716),.213,.15,AlongY);
            Brace(Alloy,BasePlate+FVector(-.055,S*.48,.716),Grip+FVector(0.,S*.48,0.),.135);
            Drum(Pearl,Grip+FVector(0.,S*.723,0.),.19,.106,AlongY);
        }
        if (Ready) Drum(Amber,Grip,.17,1.38,AlongY);
        const FVector DockPad(AquilaTimberDeck::Dock.X,AquilaTimberDeck::Dock.Y,0.);
        Drum(Carbon,DockPad+FVector(0.,0.,.088),1.52,.172);
        Drum(Steel,DockPad+FVector(0.,0.,.17),1.14,.19);
        Drum(Dark,DockPad+FVector(0.,0.,.252),.84,.116);
        Loop(K.Hover==2 ? White : Mint,DockPad+FVector(0.,0.,.286),.973,.973,.069);
        for (int32 I=0;I<14;++I)
        {
            const double A=UE_TWO_PI*I/14.;
            Box(K.Held ? Mint : Steel,DockPad+FVector(1.26*FMath::Cos(A),1.26*FMath::Sin(A),.196),
                {.16,.377,.055},FQuat(FVector::UpVector,A));
        }
        for (double S : {-1.,1.})
            Brace(Pearl,DockPad+FVector(.119,0.,.337),DockPad+FVector(-.113,S*.38,.337),.086);
        WriteAt({-5.053,0.,.061},FloorType,TEXT("G U A R D"),.435,Sea,true);

        const FVector Tray(-4.53,4.26,0.);
        Box(Steel,Tray+FVector(0.,0.,.156),{1.92,5.52,.316});
        Box(Carbon,Tray+FVector(-.92,0.,.269),{.167,5.412,.5},Lip);
        WriteAt(Tray+FVector(-1.009,0.,.332),Lip,TEXT("OR"),.252,Sun,true);
        for (int32 I=0;I<2;++I)
        {
            const double S=I ? 1. : -1.;
            const FVector PadCenter=AquilaTimberDeck::Cradles[I]-FVector(0.,0.,.51);
            const bool Hot=K.Hover==4+I;
            Box(Fitting ? Amber : Steel,Tray+FVector(.77,S*1.295,.334),{.075,2.604,.052});
            Box(Dark,PadCenter,{1.245,2.47,.095});
            Loop(Hot ? Pearl : K.Gear==I ? Mint : K.Gear<0 ? Amber : Steel,PadCenter+FVector(0.,0.,.074),
                .607,1.136,.062);
            WriteAt(Tray+FVector(-1.009,S*1.39,.332),Lip,I ? TEXT("CARGO RACK") : TEXT("ARMOR"),
                I ? .306 : .359,Hot ? Sun : Chalk,true);
            if (K.Gear==I && K.Fit[I]>.52)
                WriteAt(PadCenter+FVector(0.,0.,.077),FloorType,TEXT("FITTED"),.361,Sea,true);
        }

        // Small navigation globe. The active coastline and the lit orbit stay readable
        // at rest, without needing the motion of a rotating globe.
        const FVector GlobeAt(-2.66,-7.26,1.21);
        Drum(Carbon,GlobeAt-FVector(0.,0.,1.06),.886,.214);
        Drum(Steel,GlobeAt-FVector(0.,0.,.901),.667,.106);
        Box(Canopy,GlobeAt,FVector(1.29));
        for (int32 J=0;J<19;++J)
        {
            const double A=J*2.41+Sec*.136;
            const double Z=.79*FMath::Sin(J*8.1);
            const double Span=FMath::Sqrt(1.-Z*Z);
            const FVector Axis(Span*FMath::Cos(A),Span*FMath::Sin(A),Z);
            Box(J%4 ? (K.Site==1 ? Sapwood : Leaf) : Alloy,GlobeAt+Axis*.626,
                {.042,.254,.124+.074*(J%3)},Axis.ToOrientationQuat());
        }
        Loop(K.Hover==7 ? Pearl : Mint,GlobeAt,.91,.91,.046,FRotator(-12.,0.,22.).Quaternion(),24);
        WriteAt({-3.68,-7.26,.059},FloorType,TEXT("CHART"),.349,Sea,true);

        // Same curved path for hover, tap and drag. Raised arrows aim at the actual
        // clamps or vehicle, never the empty space left by a selected module.
        const auto Route=[&](FVector A,FVector B,FVector Bow,int32 Ink)
        {
            const int32 N=FMath::Clamp(FMath::CeilToInt((A-B).Size()*1.7),3,19);
            for (int32 I=0;I<N;++I)
            {
                const double U=.048+.906*(I+FMath::Fmod(Sec*2.1+.5,1.))/N;
                const FVector P=FMath::Lerp(A,B,U)+Bow*(4.*U*(1.-U));
                const FVector Forward=(B-A+Bow*(4.-8.*U)).GetSafeNormal();
                const FVector Side=FVector::CrossProduct(Forward,Eye-P).GetSafeNormal();
                for (double S : {-1.,1.})
                {
                    const FVector Apex=P+Forward*.087,Rear=P-Forward*.085+Side*(S*.108);
                    const FVector Shadow=(P-Eye).GetSafeNormal()*.043;
                    Brace(Carbon,Apex+Shadow,Rear+Shadow,.095);
                    Brace(Ink,Apex,Rear,.046);
                }
            }
        };
        if (Guiding)
        {
            const FVector Goals[]={Truck+FVector(.12,-.41,2.54),Ship+FVector(-1.28,-.32,2.828)};
            for (int32 I=0;I<2;++I)
            {
                if (FVector::Dist(K.Drone,Goals[I])<.9) continue;
                Route(K.Drone+FVector(0.,I ? .63 : -.63,.453),Goals[I],{0.,0.,1.04},K.Hover==I ? White : Mint);
            }
        }
        else if (Fitting)
        {
            const int32 PartIndex=K.Hover==8 ? K.Gear : K.Hover-4;
            if (PartIndex>=0)
                Route(AquilaTimberDeck::Cradles[PartIndex]+FVector(0.,0.,.64),Mount+FVector(0.,0.,.32),
                    {0.,PartIndex ? 1.92 : -1.89,1.83},Amber);
        }
    }

    if (K.Afield && K.Drone.IsNearlyZero()) return;
    // A short rehearsal on the chosen side. No projectiles enter the battle.
    const FVector AtDrone=K.Drone;
    const double T=K.GuardTime;
    const bool Rehearsing=!K.Afield && !Still && !K.Held && K.Job>=0 && T>1.03 && T<3.31;
    const double AimWeight=Rehearsing ? FMath::SmoothStep(1.03,1.73,T)-FMath::SmoothStep(2.71,3.31,T) : 0.;
    const double Inbound=FMath::SmoothStep(1.2,2.6,T);
    const FVector Bullseye(-2.44,K.Job==1 ? 7.34-.36*Inbound : -7.12+.93*Inbound,K.Job==1 ? 4.93 : 4.68);
    const FVector Patrol=FVector(-1.,-.062*AtDrone.Y,0.).GetSafeNormal();
    const FVector Direction=K.Afield && !K.Aim.IsNearlyZero() ? K.Aim.GetSafeNormal() :
        FMath::Lerp(Patrol,(Bullseye-AtDrone).GetSafeNormal(),AimWeight).GetSafeNormal();
    const double Nod=!K.Afield && !Still && K.Job>=0 && !K.Held ?
        -.295*FMath::Sin(UE_DOUBLE_PI*FMath::SmoothStep(.84,1.48,T)) : 0.;
    const FQuat Heading=Direction.ToOrientationQuat()*FQuat(FVector::RightVector,-Nod);
    const auto LocalDrone=[&](FVector P){ return AtDrone+Heading.RotateVector(P); };
    const auto PanelPart=[&](int32 Mat,FVector P,FVector Size){ Box(Mat,LocalDrone(P),Size,Heading); };
    PanelPart(Carbon,{0.,0.,0.},{1.046,1.18,.83});
    PanelPart(Alloy,{-.07,0.,.226},{1.069,1.24,.609});
    PanelPart(Ice,{-.08,0.,.552},{.62,.31,.046});
    PanelPart(Dark,{-.03,0.,-.282},{1.,.88,.424});
    PanelPart(Alloy,{.04,0.,-.416},{.701,.728,.071});
    const FQuat LensFace=Heading*AlongX;
    Drum(Steel,LocalDrone({.51,0.,.042}),.45,.124,LensFace);
    Drum(Carbon,LocalDrone({.597,0.,.042}),.389,.108,LensFace);
    Drum(Ice,LocalDrone({.663,0.,.042}),.316,.083,LensFace);
    Drum(Mint,LocalDrone({.708,0.,.042}),.234,.064,LensFace);
    Drum(Pearl,LocalDrone({.747,0.,.042}),.125,.064,LensFace);
    for (double S : {-1.,1.})
    {
        PanelPart(Dark,{-.02,S*.65,.094},{.38,.583,.284});
        PanelPart(Alloy,{.31,S*.521,-.144},{.35,.19,.58});
        PanelPart(Ochre,{.493,S*.529,-.15},{.068,.114,.269});
        Brace(Dark,LocalDrone({-.28,S*.35,.44}),LocalDrone({-.52,S*.55,.932}),.064);
        PanelPart(Mint,{-.52,S*.55,.932},{.089,.089,.149});
        const FVector Rotor=LocalDrone({-.04,S*1.035,.15});
        const FQuat Rim=Heading*FQuat(FVector::ForwardVector,S*(K.Held ? .295 : .078));
        Loop(Carbon,Rotor,.513,.513,.186,Rim,14);
        Loop(Alloy,Rotor+Rim.GetUpVector()*.125,.502,.502,.116,Rim,14);
        Loop(K.Hover==3 || K.Held ? Pearl : Mint,Rotor,.611,.611,.045,Rim,14);
        Drum(Ochre,Rotor,.134,.221,Rim);
        for (int32 J=0;J<6;++J)
        {
            const FQuat Blade=Rim*FQuat(FVector::UpVector,Sec*9.*S+J*UE_TWO_PI/6.);
            Box(Steel,Rotor+Blade.RotateVector({.269,0.,.036}),{.307,.08,.055},Blade);
        }
        PanelPart(Dark,{.08,S*.75,-.105},{.37,.25,.42});
        const FVector Socket=LocalDrone({.08,S*.751,-.21});
        const FVector Bearing=Rehearsing ? (Bullseye-Socket).GetSafeNormal() : Direction;
        const double Age=T-(S<0. ? 1.94 : 2.43);
        const double Kick=Rehearsing && Age>=0. ? .193*(1.-FMath::SmoothStep(0.,.287,Age)) : 0.;
        const FVector Breech=Socket-Bearing*Kick,Muzzle=Breech+Bearing*.875;
        Brace(Steel,Breech,Breech+Bearing*.595,.236);
        Brace(Carbon,Breech+Bearing*.59,Muzzle,.183);
        Brace(Mint,Muzzle-Bearing*.089,Muzzle,.21);
        if (Rehearsing && Age>=0. && Age<.205)
        {
            Brace(Mint,Muzzle,Bullseye,.071);
            Brace(White,Muzzle,Muzzle+Bearing*.32,.138);
            Box(Pearl,Muzzle,FVector(.36*(1.-Age/.215)),Heading);
        }
    }
    if (Rehearsing)
    {
        const double Weight=FMath::SmoothStep(1.03,1.43,T)*(1.-FMath::SmoothStep(2.61,2.71,T));
        const FQuat Display=(Eye-Bullseye).ToOrientationQuat()*AlongX;
        if (Weight>.01)
        {
            Loop(Amber,Bullseye,.539*Weight,.539*Weight,.067,Display,18);
            Box(Lamp,Bullseye,FVector(.342*Weight),Display*FQuat(FVector::UpVector,Sec*3.));
            for (int32 I=0;I<4;++I)
            {
                const double A=T*1.8+I*UE_HALF_PI;
                const FVector Radial=Display.RotateVector({FMath::Cos(A),FMath::Sin(A),0.})*Weight;
                Brace(Pearl,Bullseye+Radial*.431,Bullseye+Radial*.715,.056);
            }
        }
        const double HitAge=FMath::SmoothStep(2.61,3.17,T);
        if (HitAge>0. && HitAge<1.)
        {
            for (int32 I=0;I<12;++I)
            {
                const double A=I*UE_TWO_PI/12.;
                const FVector Dir=Display.RotateVector({FMath::Cos(A),FMath::Sin(A),0.});
                const FVector Tip=Bullseye+Dir*(.35+HitAge*(1.1+.33*(I%2)));
                Brace(I%2 ? Mint : Amber,Tip,Tip-Dir*(.408*(1.-HitAge)),.061);
            }
        }
    }
}
