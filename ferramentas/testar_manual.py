#!/usr/bin/env python3
"""Executa os exemplos P do manual usando o mesmo compilador e VM do núcleo."""
import pathlib
import re
import subprocess
import tempfile

raiz = pathlib.Path(__file__).resolve().parent.parent
fontes = re.findall(r"^~~~lp\n(.*?)^~~~\s*$", (raiz / "docs/MANUAL.md").read_text(), re.M | re.S)
esperados = ["Olá, mundo!", "45", "Resultado: 42", "14\n20", "1", "Maior de idade", "15", "720", "15", "Bem-vindo ao P!", "OK", "Ola Pedro!", "resultado 42", "720", "real 2.5 raiz 2.0 pot 8.0 arred -2 ok", "arrays 42 real 2.5", "reg 7 42 42 1.25", "ret 42 1.25", "refs 42 7 7 2.5", "glob 42 7", "refina 7 8.5 42", "txt 8 1 1 1 1 0 1", "gc 42 fixo42", "conv -12.5 -12.5 -2147483648", "9 AÇÃO CAFÉ ação ççç", "0 0", "1 4 0", "ação 0 2"]
assert len(fontes) == len(esperados), "Atualize os resultados esperados junto com os exemplos."
ponte = r'''
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "programas.h"

void copiar_texto(char *d,const char *s,size_t n){
    if(n){size_t i=0;while(i+1<n&&s[i]){d[i]=s[i];i++;}d[i]=0;}
}
size_t comprimento(const char *s){return strlen(s);}
void inteiro_texto(int32_t n,char *d){snprintf(d,12,"%d",(int)n);}
void brsh_escrever(const char *s){fputs(s,stdout);}
void brsh_linha(const char *s){puts(s);}
void brsh_numero(uint32_t n){printf("%u",(unsigned)n);}
int main(void){
    char fonte[2048];
    size_t n=fread(fonte,1,sizeof fonte-1,stdin);
    if(!feof(stdin))return 1;
    fonte[n]=0;
    if(!programa_iniciar("/exemplo.lp",fonte))return 2;
    for(unsigned i=0;i<25001&&programas_ativos();i++)programas_atualizar();
    const info_programa *p=programa_info(0);
    return !p||p->estado!=PROG_FINALIZADO||p->retorno!=0;
}
'''
with tempfile.TemporaryDirectory(prefix="manual-p-") as tmp:
    pasta = pathlib.Path(tmp)
    (pasta / "ponte.c").write_text(ponte)
    binario = pasta / "testar"
    subprocess.run(["gcc", "-std=c11", "-Wall", "-Wextra", "-I", str(raiz / "nucleo"), str(raiz / "nucleo/programas.c"), str(raiz / "nucleo/compilador_p.c"), str(raiz / "nucleo/maquina_p.c"), str(raiz / "nucleo/p_json.c"), str(raiz / "nucleo/ipc.c"), str(raiz / "nucleo/p_numerico.S"), str(raiz / "nucleo/p_memoria.S"), str(raiz / "nucleo/p_lexer.S"), str(raiz / "ferramentas/console_p_stub.c"), str(raiz / "ferramentas/p_modulos_stub.c"), str(raiz / "ferramentas/p_arquivos_stub.c"), str(pasta / "ponte.c"), "-o", str(binario)], check=True)
    casos = [
        ("funcao inteiro soma(inteiro a, inteiro b){retorne a+b;} inicio(){exibir(2+soma(19,21));retorne 0;}", "42"),
        ("funcao inteiro f(inteiro x){retorne g(x)+1;} funcao inteiro g(inteiro x){retorne x*2;} inicio(){exibir(f(20));}", "41"),
        ("funcao inteiro fat(inteiro n){se(n<=1){retorne 1;}senao{retorne n*fat(n-1);}}inicio(){exibir(fat(6));}", "720"),
        ("funcao inteiro f(inteiro a){inteiro x=a+1;retorne x;}inicio(){inteiro x=9;exibir(f(41));exibir(x);}", "429"),
        ("inicio(){inteiro v[5];inteiro i=0;inteiro s=0;enquanto(i<5){v[i]=i+1;s=s+v[i];i=i+1;}exibir(s);}", "15"),
        ("inicio(){inteiro x=0;se(falso && 1/0){x=9;}senao se(verdadeiro || 1/0){x=42;}exibir(x);}", "42"),
        ("inicio(){texto a=\"Ola\";texto b=a;se(b==\"Ola\"){exibir(b);}senao{exibir(\"erro\");}}", "Ola"),
        ("inicio(){texto a;se(a==\"\"){a=\"P\";}exibir(a);exibir(17%5);exibir(!falso);}", "P21"),
        ("inicio(){inteiro i=0;inteiro s=0;enquanto(i<10){i=i+1;se(i==3){continue;}se(i==6){pare;}s=s+i;}exibir(s);}", "12"),
        ("inicio(){se(1){inteiro x=7;exibir(x);}inteiro x=3;exibir(x);}", "73"),
        ("funcao inteiro f(){retorne 1;}inicio(){f();exibir(42);}", "42"),
        ("funcao inteiro f(inteiro n){inteiro a[2];a[0]=n;se(n>0){retorne f(n-1)+a[0];}retorne a[0];}inicio(){exibir(f(5));}", "15"),
        ("inicio(){inteiro x=0;enquanto(x<2){inteiro y=0;enquanto(y<2){y=y+1;pare;}x=x+1;}exibir(x);}", "2"),
    ]
    erros = [
        ("inicio(){inteiro a[2];exibir(a[2]);}", "Falha: Índice fora do vetor"),
        ("inicio(){inteiro a[2];a[-1]=5;}", "Falha: Índice fora do vetor"),
        ("inicio(){inteiro a[0];}", "Compilação P: Limite de variáveis locais excedido"),
        ("inicio(){texto a=\"x\";inteiro b=a;}", "Compilação P: Expressão inteira esperada"),
        ("inicio(){inteiro x=1;texto t=x;}", "Compilação P: Expressão de texto esperada"),
        ("inicio(){exibir(naoexiste(1));}", "Compilação P: Função não declarada"),
        ("funcao inteiro f(inteiro x){retorne x;}inicio(){exibir(f());}", "Compilação P: Quantidade de argumentos inválida"),
        ("funcao inteiro f(inteiro n){retorne f(n);}inicio(){exibir(f(0));}", "Falha: Limite de profundidade de chamadas"),
        ("inicio(){se(verdadeiro){inteiro x=4;}exibir(x);}", "Compilação P: Variável não declarada"),
        ("inicio(){pare;}", "Compilação P: Pare fora de um laço"),
        ("inicio(){inteiro x=x;}", "Compilação P: Variável não declarada"),
        ("inicio(){exibir(1%0);}", "Falha: Divisão por zero"),
        ("inicio(){exibir(2147483647+1);}", "Falha: Inteiro fora do limite"),
        ("inicio(){inteiro a[65];}", "Compilação P: Limite de variáveis locais excedido"),
        ("inicio(){inteiro x=1\nexibir(x);}", "Compilação P: Símbolo esperado"),
    ]
    for fonte, esperado in casos:
        r = subprocess.run([str(binario)],input=fonte,text=True,capture_output=True,timeout=5,check=True)
        resultado=r.stdout.split("Compilado e iniciado.\n",1)[1].split("\n[P 1] Retorno: 0",1)[0].strip()
        assert resultado==esperado,(fonte,esperado,resultado)
    for fonte, esperado in erros:
        r=subprocess.run([str(binario)],input=fonte,text=True,capture_output=True,timeout=5)
        assert r.returncode and esperado in r.stdout and "linha " in r.stdout,(fonte,esperado,r.stdout,r.stderr)
    print(f"OK {len(casos)} testes de funções, tipos, vetores e fluxo; {len(erros)} erros controlados.")
    for i, (fonte, esperado) in enumerate(zip(fontes, esperados), 1):
        r = subprocess.run([str(binario)], input=fonte, text=True, capture_output=True, timeout=5, check=True)
        resultado = r.stdout.split("Compilado e iniciado.\n", 1)[1].split("\n[P 1] Retorno: 0", 1)[0].strip()
        assert resultado == esperado, (i, esperado, resultado)
        print(f"OK exemplo P {i}: {resultado!r}")
print("Todos os exemplos P do manual foram verificados.")
