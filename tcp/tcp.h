#ifndef _TCP_H_
#define _TCP_H_
static __inline unsigned char GetByte(void *Pdata,unsigned int offset)
{
	return *(((unsigned char *)Pdata)+offset);
}
static __inline unsigned short GetWord(void *Pdata,unsigned int offset)
{
	return *((unsigned short*)((unsigned char *)Pdata+offset));
}
static __inline unsigned int GetDword(void *Pdata,unsigned int offset)
{
	return *((unsigned int*)((unsigned char *)Pdata+offset));
}
static __inline void SetByte(void *Pdata,unsigned int offset,unsigned char bval)
{
	*((unsigned char *)Pdata+offset) = bval;
}
static __inline void SetWord(void *Pdata,unsigned int offset,unsigned short wval)
{
	*((unsigned short*)((unsigned char*)Pdata+offset))= wval;
}
void *tcp_init(void *Pdata);
#endif