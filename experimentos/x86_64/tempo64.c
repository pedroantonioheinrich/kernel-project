/* Decodificação RTC CMOS, conversão UTC Unix, sem libc. */
typedef __UINT64_TYPE__ u64;
typedef unsigned char byte;
static unsigned dec(unsigned v,int bin)
{
    if(bin)return v;
    if((v&15)>9 || (v>>4)>9)return 256;
    return (v>>4)*10+(v&15);
}
static int bissexto(unsigned y){return y%4==0 && (y%100!=0 || y%400==0);}
__attribute__((section(".text.entrada64"),used))
u64 tempo_rtc64(const byte *r)
{
    int bin=(r[7]&4)!=0;
    unsigned sec=dec(r[0],bin),min=dec(r[1],bin),hora=dec(r[2]&0x7f,bin);
    unsigned dia=dec(r[3],bin),mes=dec(r[4],bin),ano=dec(r[5],bin),secx=dec(r[6],bin);
    if(!(r[7]&2)){
        if(hora<1 || hora>12)return ~(u64)0;
        hora=(hora%12)+((r[2]&0x80)?12:0);
    } else if(r[2]&0x80)return ~(u64)0;
    if(ano>99 || secx<19 || secx>20 || sec>59 || min>59 || hora>23 || mes<1 || mes>12 || dia<1)return ~(u64)0;
    ano+=secx*100;
    if(ano<1970 || ano>2099)return ~(u64)0;
    unsigned dias=0;
    for(unsigned y=1970;y<ano;++y)dias+=365+bissexto(y);
    for(unsigned m=1;m<=mes;++m) {
        unsigned d=(m==2)?28+bissexto(ano):((m==4||m==6||m==9||m==11)?30:31);
        if(m==mes){if(dia>d)return ~(u64)0;dias+=dia-1;}
        else dias+=d;
    }
    return (u64)dias*86400+hora*3600+min*60+sec;
}
