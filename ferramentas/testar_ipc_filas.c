#include <assert.h>
#include <stdio.h>
#include "ipc.h"
void copiar_texto(char *dest,const char *src,size_t limite){
    if(!limite)return;
    size_t n=0;while(n+1<limite&&src[n]){dest[n]=src[n];n++;}dest[n]=0;
}
int main(void){
    assert(ipc_publicar(0,100,"alfa",4)==0);
    assert(ipc_publicar(1,101,"alfa",4)==-17);
    assert(ipc_publicar(1,100,"beta",4)==-16);
    assert(ipc_publicar(1,101,"beta",4)==0);
    assert(ipc_publicar(8,102,"fora",4)==-22);
    assert(ipc_localizar("alfa",4)==100);
    uint8_t buf[128],msg[128];uint32_t origem=0;
    for(unsigned volta=0;volta<2000;volta++){
        for(unsigned j=0;j<8;j++){for(unsigned k=0;k<128;k++)msg[k]=(uint8_t)(volta+j+k);
            assert(ipc_enviar(0,101,msg,128)==128);}
        assert(ipc_enviar(0,101,msg,128)==-11);
        assert(ipc_receber(0,buf,128,&origem)==-11);
        assert(ipc_receber(1,buf,127,&origem)==-90);
        for(unsigned j=0;j<8;j++){assert(ipc_receber(1,buf,128,&origem)==128&&origem==100);
            for(unsigned k=0;k<128;k++)assert(buf[k]==(uint8_t)(volta+j+k));
            /* Reocupa uma posição durante o consumo, mantendo a ordem circular. */
            if(j==3){msg[0]=44;assert(ipc_enviar(0,101,msg,1)==1);}
        }
        assert(ipc_receber(1,buf,128,&origem)==1&&buf[0]==44);
        assert(ipc_receber(1,buf,128,&origem)==-11);
    }
    assert(ipc_enviar(0,101,msg,1)==1);
    ipc_resetar(1);assert(ipc_localizar("beta",4)==-2);
    assert(ipc_enviar(0,101,msg,1)==-2);
    assert(ipc_publicar(1,102,"beta",4)==0);
    assert(ipc_receber(1,buf,128,&origem)==-11);
    assert(ipc_fechar(0)==0&&ipc_fechar(0)==-13);
    assert(ipc_enviar(0,102,msg,1)==-13);
    puts("OK IPC: 2000 voltas da fila, 18000 mensagens, limites e reutilização.");
    return 0;
}
