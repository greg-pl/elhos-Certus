#include "stdio.h"
#include "ErrorsDef.h"


const char *GetErrStr(int code)
{
  static char buf[20];
  
  switch(code){
    case stOK                   : return("stOK");
    case stUserBreak            : return("UserBreak");
    case stCrcError             : return("CrcError");
    case stParamError           : return("ParamError");
    case stProducerErr          : return("stProducerErr");
    case flpLOCK_ERR            : return("flpLOCK_ERR");
    case flpPROG_ERR            : return("flpPROG_ERR");
    case stIIC_NO_ACK           : return("stIIC_NO_ACK");
    case stIIC_WP_ERR           : return("stIIC_WP_ERR");
    case stIicRtcInvalid        : return("stIicRtcInvalid");

    case stUSB_Locked           : return("stUSB_Locked"); 
    case stUSB_Aborted          : return("stUSB_Aborted");
    case stUSB_Reset            : return("stUSB_Reset");  

    default: 
      snprintf(buf,sizeof(buf),"Err:%d",code);
      return(buf);
  }
}        



