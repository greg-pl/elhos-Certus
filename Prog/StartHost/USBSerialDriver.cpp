#ifndef NOTRACE
#define NOTRACE
#endif

#include "trace.h"
#include "string.h"

#include "USBDriver.h"
#include "USBSerialDriver.h"
#include "main.h"
#include "ErrorsDef.h"


   
void TLineCoding::Initialize(dword bitrate,byte stopbits,byte parity,byte databits)
{
  ASSERT(stopbits <= TWOSTOPBITS,
         "CDCLineCoding_Initialize: Invalid stopbits value (%d)\n\r",
         stopbits);
  ASSERT(parity <= SPACEPARITY,
         "CDCLineCoding_Initialize: Invalid parity value (%d)\n\r",
         parity);
  ASSERT(((databits >= 5) && (databits <= 8)) || (databits == 16),
         "CDCLineCoding_Initialize: Invalid databits value (%d)\n\r",
         databits);

  R.dwDTERate = bitrate;
  R.bCharFormat = stopbits;
  R.bParityType = parity;
  R.bDataBits = databits;  
}  



TUSBSerialDriver::TUSBSerialDriver(TUSBDriver *aUSBDriver)  : TEndPointOwner::TEndPointOwner()
{
  FUSBDriver = aUSBDriver;
  OutEndPoint     = new TEndPoint(this,aUSBDriver,CDCDSerialDriverDescriptors_DATAOUT);
  InEndPoint      = new TEndPoint(this,aUSBDriver,CDCDSerialDriverDescriptors_DATAIN);
  NotifyEndPoint  = new TEndPoint(this,aUSBDriver,CDCDSerialDriverDescriptors_NOTIFICATION);
  aUSBDriver->AddEndPoint(OutEndPoint);
  aUSBDriver->AddEndPoint(InEndPoint);
  aUSBDriver->AddEndPoint(NotifyEndPoint);
  aUSBDriver->RegisterUser(this);
  
  lineCoding.Initialize(115200,TLineCoding::ONESTOPBIT,TLineCoding::NOPARITY,8);
    
  FRTS = false;
  FDTR = false;
  FserialState = 0;
}  





bool TUSBSerialDriver::IsDtePresent(TUSBRequest *request)
{
  return((request->GetValue() & 0x0001) != 0);
}

bool TUSBSerialDriver::ActivateCarrier(TUSBRequest *request)
{
  return((request->GetValue() & 0x0002) != 0);
}



void TUSBSerialDriver::OnDataRecived(TEndPoint *ept, Transfer *trn)
{
  if (ept->eptnum()==CDCDSerialDriverDescriptors_DATAOUT)
  {
    trace_LOG(trace_INFO, "UserRead(T=%u R=%u) ",trn->transferred,trn->remaining);
    OnRecived(trn);
  }
}

void TUSBSerialDriver::OnDataSended(TEndPoint *ept, Transfer *trn)
{
  if (ept->eptnum()==CDCDSerialDriverDescriptors_DATAIN)
  {
    trace_LOG(trace_INFO, "UserWrite ");
    OnSended(trn);
  }
}

bool TUSBSerialDriver::OnRequestReceived(TUSBRequest *R)
{
  trace_LOG(trace_INFO, "NewReq ");
  switch (R->GetRequest()) {
    case SETLINECODING:
      trace_LOG(trace_INFO, "sLineCoding ");
      FUSBDriver->ReadCtrlPipe(this,tgcpLNC,(void *) &(lineCoding.R),sizeof(CDCLineCoding));
      return(true);  
    case GETLINECODING:
      trace_LOG(trace_INFO, "gLineCoding ");
      FUSBDriver->WriteCtrlPipe(this,tgcpWR,(void *) &(lineCoding.R),sizeof(CDCLineCoding));
      return(true);  
    case SETCONTROLLINESTATE:
      FRTS = ActivateCarrier(R);  
      FDTR = IsDtePresent(R);           
      trace_LOG(trace_INFO,"sControlLineState(RTS=%d, DTR=%d) ",FRTS,FDTR);
      FUSBDriver->WriteCtrlPipe(this,tgcpWR,0,0);
      OnCtrlLineChg();
      return(true);  
    default:
      return(false);  
  }
}
  
void TUSBSerialDriver::OnCtrlPipeTransf(Transfer *trn)
{
  if (trn->Sender==this)
  {
    trace_LOG(trace_INFO, "ocptX(%d) ",trn->Tag);
    switch(trn->Tag){
    case tgcpLNC:
      trace_LOG(trace_INFO, "SetLineCodingCallback ");
      FUSBDriver->WriteCtrlPipe(this,tgcpWR,0,0);
      break;
    }    
  }
}

void TUSBSerialDriver::SetSerialState(word serialState)
{
  if (serialState != FserialState) 
  {
    FserialState = serialState;
    NotifyEndPoint->HdWrite(this,0,&FserialState,2);
    // Reset one-time flags
    FserialState &= ~(STATE_OVERRUN | STATE_PARITY | STATE_FRAMING | STATE_RINGSIGNAL | STATE_BREAK);
  }
}

bool TUSBSerialDriver::IsReading()
{
  return(OutEndPoint->IsWorking());
}  

int  TUSBSerialDriver::Read(void *data, dword size)
{
  if (FUSBDriver->IsConfigured())
  {
    return(OutEndPoint->HdRead(this,tgURD,data,size));
  }  
  else
    return(stUSBNotConfigured);
}


bool TUSBSerialDriver::IsWriting()
{
  return(InEndPoint->IsWorking());
}  
       
int  TUSBSerialDriver::Write(const void *data,dword size)
{
  if (FUSBDriver->IsConfigured())
    return(InEndPoint->HdWrite(this,tgUWR,data,size));
  else
    return(stUSBNotConfigured);
}

int  TUSBSerialDriver::WriteStr(const char *data)
{
  return(Write(data,strlen(data)));
}

