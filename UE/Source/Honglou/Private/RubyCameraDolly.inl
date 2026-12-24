// Editor/test only. Live scene frames go straight into the local video encoder.
// None of these process or file paths are compiled into the packaged game.
#include "FrameGrabber.h"
#include "Slate/SceneViewport.h"
#include "Widgets/SViewport.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformMisc.h"
struct FRubyDolly
{
    TUniquePtr<FFrameGrabber> Screen;
    FProcHandle Child;
    FIntPoint Size;
    void* Input=nullptr;
    void* Sender=nullptr;
    void* Reader=nullptr;
    void* Output=nullptr;
    FString Active,Target;
    int32 Issued=0,Written=0,Total=144;
    double Slope=1.;
    void Flush()
    {
        if(!Reader)return;
        const FString Buffer=FPlatformProcess::ReadPipe(Reader);
        if(!Buffer.IsEmpty())UE_LOG(LogTemp,Display,TEXT("HL_CAMERA_PIPE %s"),*Buffer);
    }
    bool Stop()
    {
        if(Screen)
        {
            Screen->StopCapturingFrames();
            Screen->Shutdown();Screen.Reset();
        }
        if(Sender || Input){FPlatformProcess::ClosePipe(Input,Sender);Sender=Input=nullptr;}
        int32 Result=-1;
        if(Child.IsValid())
        {
            FPlatformProcess::WaitForProc(Child);
            Flush();FPlatformProcess::GetProcReturnCode(Child,&Result);
            FPlatformProcess::CloseProc(Child);
        }
        if(Reader || Output){FPlatformProcess::ClosePipe(Reader,Output);Reader=Output=nullptr;}
        return Result==0 && Written==Total && IFileManager::Get().FileSize(*Active)>4096 &&
            IFileManager::Get().Move(*Target,*Active,true,true,false,true);
    }
    ~FRubyDolly(){ if(Screen || Child.IsValid() || Sender || Reader)Stop(); }
    bool Begin(const FString& OutPath,int32 Number,int32 Frames)
    {
        if(!GEngine || !GEngine->GameViewport)return false;
        const auto Widget=GEngine->GameViewport->GetGameViewportWidget();
        if(!Widget)return false;
        auto Scene=StaticCastSharedPtr<FSceneViewport>(Widget->GetViewportInterface().Pin());
        if(!Scene.IsValid())return false;
        Size=Scene->GetSizeXY();
        if(Size.X<320 || Size.Y<180 || (Size.X&1) || (Size.Y&1))return false;
        Target=OutPath;
        Active=OutPath+TEXT(".tmp.mp4");
        Total=FMath::Clamp(Frames,24,960);
        Issued=Written=0;
        Slope=Number%2==0?1.:-1.;
        const FString Tool=FPlatformMisc::GetEnvironmentVariable(TEXT("HONGLOU_ENCODER"));
        if(Tool.IsEmpty() || !FPaths::FileExists(Tool))return false;
        // Limit the two queues of uncompressed BGRA frames. A slow encode
        // applies backpressure to capture, never a dropped or repeated frame.
        const FString Params=FString::Printf(TEXT("-hide_banner -nostats -loglevel error -y -thread_queue_size 3 -threads 1 -f rawvideo -pix_fmt bgra -video_size %dx%d -framerate 24 -i pipe:0 -an -c:v h264_nvenc -preset p4 -rc vbr -b:v 0 -cq 17 -g 48 -pix_fmt yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 -movflags +faststart \"%s\""),Size.X,Size.Y,*Active);
        if(!FPlatformProcess::CreatePipe(Input,Sender,true) || !FPlatformProcess::CreatePipe(Reader,Output))return false;
        Child=FPlatformProcess::CreateProc(*Tool,*Params,false,true,true,nullptr,0,nullptr,Output,Input,Output);
        FPlatformProcess::ClosePipe(Input,Output);Input=Output=nullptr;
        if(!Child.IsValid())return false;
        Screen=MakeUnique<FFrameGrabber>(Scene.ToSharedRef(),Size,PF_B8G8R8A8,3);
        Screen->StartCapturingFrames();
        return true;
    }
    bool Pull()
    {
        if(!Child.IsValid() || !FPlatformProcess::IsProcRunning(Child)) {Flush();return false;}
        for(auto& Frame:Screen->GetCapturedFrames())
        {
            if(Frame.ColorBuffer.Num()!=Size.X*Size.Y)return false;
            const auto* Raw=reinterpret_cast<const uint8*>(Frame.ColorBuffer.GetData());
            int32 Bytes=Size.X*Size.Y*4;
            while(Bytes>0)
            {
                int32 Emitted=0;
                if(!FPlatformProcess::WritePipe(Sender,Raw,Bytes,&Emitted) || Emitted<=0){Flush();return false;}
                Raw+=Emitted;Bytes-=Emitted;
            }
            ++Written;
        }
        return true;
    }
    void Place(FRubyJourney& J,const FVector& Start,const FVector& Look,double Angle,int32 N) const
    {
        const double T=FMath::Clamp(double(N)/FMath::Max(1,Total-1),0.,1.);
        const auto Rot=(Look-Start).Rotation();
        const FVector Right=FRotator(0.,Rot.Yaw+90.,0.).Vector();
        const double Arc=.5-.5*FMath::Cos(T*UE_DOUBLE_PI);
        const FVector Offset=(Right*(Slope*(T-.5)*27.)+Rot.Vector()*(T*22.)+
                              FVector::UpVector*(6.*Arc))*(J.bInside?.59:1.);
        const FVector Eye=Start+Offset;
        const FRotator Aim(Rot.Pitch+(T-.5)*(J.bInside?2.:3.7),Rot.Yaw+Slope*(T-.5)*(J.bInside?12.4:8.6),0.);
        J.PC.Eye->SetActorLocationAndRotation(Eye,Aim);
        J.PC.Air->SetView(Eye,J.bInside,false);
        J.SetLens(Angle-T*2.57);
    }
    void Capture(FRubyJourney& J,const FVector& Origin,const FVector& Aim,double Fov)
    {
        if(Issued>=Total || Issued-Written>=4)return;
        Place(J,Origin,Aim,Fov,Issued);
        Screen->CaptureThisFrame(nullptr);++Issued;
    }
};

