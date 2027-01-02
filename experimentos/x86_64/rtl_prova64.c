/* Driver de prova x64 RTL8139. A única comunicação é ARP ao gateway
 * virtual 10.0.2.2 em QEMU restrict=on. Sem DNS/TCP, sem rede externa.
 * DMA em quatro páginas supervisor já validadas, sem alterar disco real. */
typedef __UINT8_TYPE__ u8;
typedef __UINT16_TYPE__ u16;
typedef __UINT32_TYPE__ u32;
typedef __UINT64_TYPE__ u64;
#define RX_BYTES 8192u
#define TX_OFF 12288u
#define DMA_BYTES 16384u
struct rtl_result64 {u32 pci_count,pci_id,io,tx,rx;u8 mac[6],gateway[6];};
_Static_assert(sizeof(struct rtl_result64)==32,"ABI RTL64");
static inline void out8(u16 p,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p):"memory");}
static inline void out16(u16 p,u16 v){__asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p):"memory");}
static inline void out32(u16 p,u32 v){__asm__ volatile("outl %0,%1"::"a"(v),"Nd"(p):"memory");}
static inline u8 in8(u16 p){u8 v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p):"memory");return v;}
static inline u16 in16(u16 p){u16 v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p):"memory");return v;}
static inline u32 in32(u16 p){u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"Nd"(p):"memory");return v;}
static u32 pci_ler(u32 endereco,u32 reg){out32(0xcf8,endereco|(reg&0xfcu));return in32(0xcfc);}
static u16 pci_cmd(u32 end){out32(0xcf8,end|4);return in16(0xcfc);}
static void pci_cmd_gravar(u32 end,u16 v){out32(0xcf8,end|4);out16(0xcfc,v);}
static int reset(u16 base){
    out8(base+0x37,0x10);
    for(u32 i=0;i<1000000;i++){if(!(in8(base+0x37)&0x10))return 1;__asm__ volatile("pause");}
    return 0;
}
static u8 rx8(volatile const u8 *dma,u32 off){return dma[off&(RX_BYTES-1)];}
static u16 rx16(volatile const u8 *dma,u32 off){return (u16)(rx8(dma,off)|(u16)rx8(dma,off+1)<<8);}
static void tick(void){__asm__ volatile("sti; hlt; cli":::"memory");}
static int resposta_arp(volatile const u8 *dma,u32 inicio,u32 n,const struct rtl_result64 *r,u8 *gateway){
    if(n<42||rx8(dma,inicio+12)!=8||rx8(dma,inicio+13)!=6||
       rx8(dma,inicio+14)||rx8(dma,inicio+15)!=1||
       rx8(dma,inicio+16)!=8||rx8(dma,inicio+17)||
       rx8(dma,inicio+18)!=6||rx8(dma,inicio+19)!=4||
       rx8(dma,inicio+20)||rx8(dma,inicio+21)!=2)return 0;
    if(rx8(dma,inicio+28)!=10||rx8(dma,inicio+29)||rx8(dma,inicio+30)!=2||rx8(dma,inicio+31)!=2||
       rx8(dma,inicio+38)!=10||rx8(dma,inicio+39)||rx8(dma,inicio+40)!=2||rx8(dma,inicio+41)!=15)return 0;
    unsigned nao_zero=0,nao_ff=0;
    for(unsigned i=0;i<6;i++){
        u8 m=rx8(dma,inicio+22+i);
        if(rx8(dma,inicio+i)!=r->mac[i]||rx8(dma,inicio+32+i)!=r->mac[i]||rx8(dma,inicio+6+i)!=m)return 0;
        nao_zero|=m;nao_ff|=(u8)~m;gateway[i]=m;
    }
    return nao_zero&&nao_ff&&!(gateway[0]&1);
}
__attribute__((used,section(".text.entrada64")))
int rtl_prova64(volatile u64 *ticks,volatile u8 *dma,struct rtl_result64 *r){
    if(!ticks||!dma||!r||(u64)dma!=0x213000)return -1;
    for(unsigned i=0;i<sizeof *r;i++)((u8*)r)[i]=0;
    u32 end=0;
    /* PCI bus 0. Consulta somente função presente e cabeçalho multifunção. */
    for(unsigned d=0;d<32;d++)for(unsigned f=0;f<8;f++){
        u32 a=0x80000000u|(d<<11)|(f<<8),id=pci_ler(a,0);
        if((id&0xffffu)==0xffffu){if(!f)break;continue;}
        ++r->pci_count;
        if(id==0x813910ecu&&!end){end=a;r->pci_id=id;}
        if(!f&&!(pci_ler(a,0x0c)&0x00800000u))break;
    }
    if(!r->pci_count)return -2;
    if(!end)return 0;
    if((pci_ler(end,8)>>16)!=0x0200u)return -3;
    u32 bar=pci_ler(end,0x10);
    if(!(bar&1)||!(bar&0xfffcu)||(bar&~0xffffu)||(bar&0xfffcu)>0xff00u)return -4;
    u16 base=(u16)(bar&0xfffcu);r->io=base;
    u16 anterior=pci_cmd(end);int rc=-5;
    pci_cmd_gravar(end,(u16)(anterior|5));
    if((pci_cmd(end)&5)!=5)goto fim_pci;
    out8(base+0x52,0);
    if(!reset(base)){pci_cmd_gravar(end,(u16)(anterior&~4u));return rc;}
    for(unsigned i=0;i<DMA_BYTES;i++)dma[i]=0;
    unsigned nz=0,nf=0;
    for(unsigned i=0;i<6;i++){r->mac[i]=in8(base+i);nz|=r->mac[i];nf|=(u8)~r->mac[i];}
    if(!nz||!nf||(r->mac[0]&1)){rc=-6;goto fim_dma;}
    out16(base+0x3c,0);
    out16(base+0x3e,0xffff);
    out32(base+0x30,(u32)(u64)dma);
    out32(base+0x20,(u32)(u64)(dma+TX_OFF));
    out16(base+0x38,0xfff0);
    out8(base+0x37,0x0c);
    out32(base+0x44,(7u<<13)|(7u<<8)|0x0au);
    out32(base+0x40,(3u<<24)|(6u<<8));
    if(!(in32(base+0x10)&(1u<<13))){rc=-7;goto fim_dma;}
    volatile u8 *t=dma+TX_OFF;
    for(unsigned i=0;i<6;i++){t[i]=0xff;t[6+i]=r->mac[i];t[22+i]=r->mac[i];}
    t[12]=8;t[13]=6;t[14]=0;t[15]=1;t[16]=8;t[17]=0;t[18]=6;t[19]=4;t[20]=0;t[21]=1;
    t[28]=10;t[29]=0;t[30]=2;t[31]=15;
    t[38]=10;t[39]=0;t[40]=2;t[41]=2;
    __asm__ volatile("":::"memory");
    out32(base+0x10,60);r->tx=1;
    u64 prazo=*ticks+200;u32 off=0;
    rc=-8;
    while(*ticks<prazo){
        if(in16(base+0x3e)&0x50){rc=-9;break;}
        if(in8(base+0x37)&1){tick();continue;}
        u16 status=rx16(dma,off),n=rx16(dma,off+2);
        if(n==0xfff0){tick();continue;}
        if(n<18||n>1522){rc=-10;break;}
        if((status&1)&&resposta_arp(dma,off+4,n-4,r,r->gateway)){
            ++r->rx;rc=1;break;
        }
        off=((off+4+n+3)&~3u)&(RX_BYTES-1);
        out16(base+0x38,(u16)(off-16));
        out16(base+0x3e,3);
        ++r->rx;
        if(r->rx>=32){rc=-11;break;}
    }
fim_dma:
    out16(base+0x3c,0);
    out8(base+0x37,0);
    if(!reset(base)){
        pci_cmd_gravar(end,(u16)(anterior&~4u));
        if(rc==1)rc=-12;
    }else pci_cmd_gravar(end,anterior);
    for(unsigned i=0;i<DMA_BYTES;i++)dma[i]=0;
    return rc;
fim_pci:
    pci_cmd_gravar(end,anterior);
    return rc;
}
