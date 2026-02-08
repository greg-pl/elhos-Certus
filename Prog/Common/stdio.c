#include <stdio.h>
#include <string.h>
#include <stdarg.h>

//------------------------------------------------------------------------------
//         Local definitions
//------------------------------------------------------------------------------

/// Maximum string size allowed (in bytes).
#define MAX_STRING_SIZE         100

//------------------------------------------------------------------------------
//         Global variables
//------------------------------------------------------------------------------

/// Required for proper compilation.
// struct _reent r = {0, (FILE *) 0, (FILE *) 1, (FILE *) 0};
// struct _reent *_impure_ptr = &r;

struct _reent *_impure_ptr = (struct _reent *)(0x100000);

//------------------------------------------------------------------------------
//         Local functions
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/// Writes a character inside the given string. Returns 1.
/// \param pStr  Storage string.
/// \param c  Character to write.
//------------------------------------------------------------------------------
signed int PutChar(char *pStr, char c);
signed int PutChar(char *pStr, char c)
{
  *pStr = c;
  return 1;
}

//------------------------------------------------------------------------------
/// Writes a string inside the given string.
/// Returns the size of the written
/// string.
/// \param pStr  Storage string.
/// \param pSource  Source string.
//------------------------------------------------------------------------------
signed int PutString(char *pStr, int width, int precision, const char *pSource);
signed int PutString(char *pStr, int width, int precision, const char *pSource)
{
  signed int num;
  int L;

  L=strlen(pSource);

  num = 0;
  if (precision>=0)
  {
    while(L<precision)
    {
      *pStr++ = ' ';
      num++;
      L++;
    }      
  }    

  while (*pSource != 0) 
  {
    *pStr++ = *pSource++;
    num++;
  }
  if (width>0)
  {
    while(num<width)
    {
      *pStr++ = ' ';
      num++;
    }      
  }    
  return(num);
}

//------------------------------------------------------------------------------
/// Writes an unsigned int inside the given string, using the provided fill &
/// width parameters.
/// Returns the size in characters of the written integer.
/// \param pStr  Storage string.
/// \param fill  Fill character.
/// \param width  Minimum integer width.
/// \param value  Integer value.
//------------------------------------------------------------------------------
signed int PutUnsignedInt(char *pStr,char fill,signed int width,unsigned int value);
signed int PutUnsignedInt(char *pStr,char fill,signed int width,unsigned int value)
{
  signed int num = 0;

  // Take current digit into account when calculating width
  width--;

  // Recursively write upper digits
  if ((value / 10) > 0) 
  {
    num = PutUnsignedInt(pStr, fill, width, value / 10);
    pStr += num;
  }
  else  // Write filler characters
  {
    while (width > 0) 
    {
      PutChar(pStr, fill);
      pStr++;
      num++;
      width--;
    }
  }

  // Write lower digit
  num += PutChar(pStr, (value % 10) + '0');

  return num;
}



////------------------------------------------------------------------------------
/// Writes a signed int inside the given string, using the provided fill & width
/// parameters.
/// Returns the size of the written integer.
/// \param pStr  Storage string.
/// \param fill  Fill character.
/// \param width  Minimum integer width.
/// \param value  Signed integer value.
////------------------------------------------------------------------------------
signed int PutSignedInt(char *pStr, char fill, signed int width, signed int value);
signed int PutSignedInt(char *pStr, char fill, signed int width, signed int value)
{
  signed int num = 0;
  unsigned int absolute;

  // Compute absolute value
  if (value < 0) 
  {
    absolute = -value;
  }
  else 
  {
    absolute = value;
  }

  // Take current digit into account when calculating width
  width--;

  // Recursively write upper digits
  if ((absolute / 10) > 0) 
  {
    if (value < 0) 
    {
      num = PutSignedInt(pStr, fill, width, -(absolute / 10));
    }
    else 
    {
      num = PutSignedInt(pStr, fill, width, absolute / 10);
    }
    pStr += num;
  }
  else 
  {
    // Reserve space for sign
    if (value < 0) 
    {
      width--;
    }

    // Write filler characters
    while (width > 0) 
    {
      PutChar(pStr, fill);
      pStr++;
      num++;
      width--;
    }

    // Write sign
    if (value < 0) 
    {
      num += PutChar(pStr, '-');
      pStr++;
    }
  }

  // Write lower digit
  num += PutChar(pStr, (absolute % 10) + '0');

  return num;
}

//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
signed int PutRes(char *pStr,signed int width,signed int divider,unsigned int value);
signed int PutRes(char *pStr,signed int width,signed int divider,unsigned int value)
{
  unsigned char i;
  
  for(i=0;i<width;i++)
  {
    divider/=10;
    PutChar(pStr++,(value / divider)+'0');
    value %=divider;
  }       
  return(width);    
}

signed int PutFloat(char *pStr, char fill, signed int width, char precision, double value);
signed int PutFloat(char *pStr, char fill, signed int width, char precision, double value)
{
  int divider;
  int Cal,Res;
  int w1;
  int n,n1;
  float Okr;
  
  n=0;
  if (value<0)
  {
    value=-value;
    PutChar(pStr++,'-'); 
    n++;
  }    
  switch (precision){
    case 0 : divider=0;       w1=0; Okr=0.5;      break;// bez kropki
    case 1 : divider=10;      w1=2; Okr=0.05;     break;//
    case 2 : divider=100;     w1=3; Okr=0.005;    break;//
    default:
    case (char)-1:
    case 3 : divider=1000;    w1=4; Okr=0.0005;   break;//  
    case 4 : divider=10000;   w1=5; Okr=0.00005;  break;//
    case 5 : divider=100000;  w1=6; Okr=0.000005; break;//
  }    
  Cal = (int)value;
  Res = ((int)(value*divider+Okr))%divider;
  n1=PutUnsignedInt(pStr,fill,width-w1-n,Cal);
  n += n1;
  if (w1>0)
  {
    w1--;
    pStr+=n1;
    if (n<width || width==0)
    {
      PutChar(pStr++,'.'); 
      n++;
      if (w1>width-n && width!=0) w1=width-n;
      if (w1>0)
      {
        n+=PutRes(pStr,w1,divider,Res);
      }        
    }      
  }    
  return(n);
}  


//------------------------------------------------------------------------------
/// Writes an hexadecimal value into a string, using the given fill, width &
/// capital parameters.
/// Returns the number of char written.
/// \param pStr  Storage string.
/// \param fill  Fill character.
/// \param width  Minimum integer width.
/// \param maj  Indicates if the letters must be printed in lower- or upper-case.
/// \param value  Hexadecimal value.
//------------------------------------------------------------------------------
signed int PutHexa(char *pStr,char fill,signed int width,unsigned char maj,unsigned int value);
signed int PutHexa(char *pStr,char fill,signed int width,unsigned char maj,unsigned int value)
{
  signed int num = 0;

  // Decrement width
  width--;

  // Recursively output upper digits
  if ((value >> 4) > 0) 
  {
    num += PutHexa(pStr, fill, width, maj, value >> 4);
    pStr += num;
  }
  // Write filler chars
  else 
  {
    while (width > 0) 
    {
      PutChar(pStr, fill);
      pStr++;
      num++;
      width--;
    }
  }

  // Write current digit
  if ((value & 0xF) < 10)
  {
    PutChar(pStr, (value & 0xF) + '0');
  }
  else if (maj)
  {
    PutChar(pStr, (value & 0xF) - 10 + 'A');
  }
  else
  {
    PutChar(pStr, (value & 0xF) - 10 + 'a');
  }
  num++;

  return num;
}

//------------------------------------------------------------------------------
//         Global functions
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/// Stores the result of a formatted string into another string. Format
/// arguments are given in a va_list instance.
/// Return the number of characters written.
/// \param pStr    Destination string.
/// \param length  Length of Destination string.
/// \param pFormat Format string.
/// \param ap      Argument list.
//------------------------------------------------------------------------------
signed int vsnprintf(char *pStr, size_t length, const char *pFormat, va_list ap)
{
  unsigned char width;
  char   fill;
  int    precision;
  int    num = 0;
  int    size = 0;

  // Clear the string
  if (pStr) 
  {
      *pStr = 0;
  }

  // Phase string
  while (*pFormat != 0 && size < length) 
  {
    if (*pFormat != '%')            // Normal character
    {
      *pStr++ = *pFormat++;
      size++;
    }
    else if (*(pFormat+1) == '%')   // Escaped '%'
    {
      *pStr++ = '%';
      pFormat += 2;
      size++;
    }
    else            // Token delimiter
    {
      fill = ' ';
      width = 0;
      precision=-1;
      pFormat++;

      // Parse filler
      if (*pFormat == '0') 
      {
        fill = '0';
        pFormat++;
      }

      // Parse width
      while ((*pFormat >= '0') && (*pFormat <= '9')) 
      {
        width = (width*10) + *pFormat-'0';
        pFormat++;
      }
      if (*pFormat=='.')
      {
        pFormat++;
        precision=0;
        while ((*pFormat >= '0') && (*pFormat <= '9')) 
        {
          precision = (precision*10) + *pFormat-'0';
          pFormat++;
        }
      }        
      if (*pFormat == '*') 
      {
        width = va_arg(ap, unsigned int);
        pFormat++;
      }

      // Check if there is enough space
      if (size + width > length) 
      {
        width = length - size;
      }
  
      // Parse type
      switch (*pFormat) {
      case 'd': 
      case 'i': num = PutSignedInt(pStr, fill, width, va_arg(ap, signed int)); break;
      case 'u': num = PutUnsignedInt(pStr, fill, width, va_arg(ap, unsigned int)); break;
      case 'x': num = PutHexa(pStr, fill, width, 0, va_arg(ap, unsigned int)); break;
      case 'X': num = PutHexa(pStr, fill, width, 1, va_arg(ap, unsigned int)); break;
      case 's': num = PutString(pStr, width, precision, va_arg(ap, char *)); break;
      case 'c': num = PutChar(pStr, va_arg(ap, unsigned int)); break;
      case 'f': num = PutFloat(pStr,fill,width,precision, va_arg(ap, double)); break;
      default:
        return EOF;
      }

      pFormat++;
      pStr += num;
      size += num;
    }
  }

  // NULL-terminated (final \0 is not counted)
  if (size < length) 
  {
    *pStr = 0;
  }
  else 
  {
    *(--pStr) = 0;
    size--;
  }
  return size;
}

//------------------------------------------------------------------------------
/// Stores the result of a formatted string into another string. Format
/// arguments are given in a va_list instance.
/// Return the number of characters written.
/// \param pString Destination string.
/// \param length  Length of Destination string.
/// \param pFormat Format string.
/// \param ...     Other arguments
//------------------------------------------------------------------------------
signed int snprintf(char *pString, size_t length, const char *pFormat, ...)
{
    va_list    ap;
    signed int rc;

    va_start(ap, pFormat);
    rc = vsnprintf(pString, length, pFormat, ap);
    va_end(ap);

    return rc;
}

//------------------------------------------------------------------------------
/// Stores the result of a formatted string into another string. Format
/// arguments are given in a va_list instance.
/// Return the number of characters written.
/// \param pString  Destination string.
/// \param pFormat  Format string.
/// \param ap       Argument list.
//------------------------------------------------------------------------------
signed int vsprintf(char *pString, const char *pFormat, va_list ap)
{
    return vsnprintf(pString, MAX_STRING_SIZE, pFormat, ap);
}

//------------------------------------------------------------------------------
/// Outputs a formatted string on the given stream. Format arguments are given
/// in a va_list instance.
/// \param pStream  Output stream.
/// \param pFormat  Format string
/// \param ap  Argument list.
//------------------------------------------------------------------------------
extern signed int fputs_uni(const char *pStr, FILE *pStream,unsigned char aad_n);


signed int vfprintf(FILE *pStream, const char *pFormat, va_list ap)
{
    char pStr[MAX_STRING_SIZE];
    char pError[] = "stdio.c: increase MAX_STRING_SIZE\n\r";

    // Write formatted string in buffer
    if (vsprintf(pStr, pFormat, ap) >= MAX_STRING_SIZE)
    {
        fputs_uni(pError, stderr, 0);
        while (1); // Increase MAX_STRING_SIZE
    }

    // Display string
    return(fputs_uni(pStr,pStream,0));
}

//------------------------------------------------------------------------------
/// Outputs a formatted string on the DBGU stream. Format arguments are given
/// in a va_list instance.
/// \param pFormat  Format string
/// \param ap  Argument list.
//------------------------------------------------------------------------------
signed int vprintf(const char *pFormat, va_list ap)
{
    return vfprintf(stdout, pFormat, ap);
}

//------------------------------------------------------------------------------
/// Outputs a formatted string on the given stream, using a variable number of
/// arguments.
/// \param pStream  Output stream.
/// \param pFormat  Format string.
//------------------------------------------------------------------------------
signed int fprintf(FILE *pStream, const char *pFormat, ...)
{
    va_list ap;
    signed int result;

    // Forward call to vfprintf
    va_start(ap, pFormat);
    result = vfprintf(pStream, pFormat, ap);
    va_end(ap);

    return result;
}

//------------------------------------------------------------------------------
/// Outputs a formatted string on the DBGU stream, using a variable number of
/// arguments.
/// \param pFormat  Format string.
//------------------------------------------------------------------------------
signed int printf(const char *pFormat, ...)
{
    va_list ap;
    signed int result;

    // Forward call to vprintf
    va_start(ap, pFormat);
    result = vprintf(pFormat, ap);
    va_end(ap);

    return result;
}

//------------------------------------------------------------------------------
/// Writes a formatted string inside another string.
/// \param pStr  Storage string.
/// \param pFormat  Format string.
//------------------------------------------------------------------------------
signed int sprintf(char *pStr, const char *pFormat, ...)
{
    va_list ap;
    signed int result;

    // Forward call to vsprintf
    va_start(ap, pFormat);
    result = vsprintf(pStr, pFormat, ap);
    va_end(ap);

    return result;
}

//------------------------------------------------------------------------------
/// Outputs a string on stdout.
/// \param pStr  String to output.
//------------------------------------------------------------------------------
signed int puts(const char *pStr)
{
  return fputs(pStr, stdout);
}

