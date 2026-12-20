#pragma once

#include "CoreMinimal.h"

namespace AquilaSkyNoise
{
    inline float Grid(int32 X,int32 Y)
    {
        uint32 V=uint32(X)*0x8da6b343u+uint32(Y)*0xd8163841u;
        V=(V^(V>>16))*0x7feb352du;
        V=(V^(V>>15))*0x846ca68bu;
        return float((V^(V>>16))&65535u)/32767.5f-1.f;
    }
    inline float Noise(float X,float Y)
    {
        const int32 I=FMath::FloorToInt(X),J=FMath::FloorToInt(Y);
        float A=X-I,B=Y-J;
        A=A*A*(3.f-2.f*A);
        B=B*B*(3.f-2.f*B);
        return FMath::Lerp(FMath::Lerp(Grid(I,J),Grid(I+1,J),A),
                           FMath::Lerp(Grid(I,J+1),Grid(I+1,J+1),A),B);
    }
    inline float Field(float X,float Y,int32 Layers)
    {
        float Value=0.f,Weight=.58f;
        for (int32 J=0; J<Layers; ++J)
        {
            Value+=Weight*Noise(X,Y);
            const float Old=X;
            X=X*1.65f+Y*1.24f+35.7f;
            Y=Y*1.65f-Old*1.24f-5.1f;
            Weight*=.57f;
        }
        return Value;
    }
}
