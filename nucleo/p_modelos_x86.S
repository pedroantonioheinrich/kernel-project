/* Modelos de código do aplicativo BRX. Copiados para RX do processo; jamais
 * chamados pelo kernel. Intel i386, independentes da posição. */
.intel_syntax noprefix
.code32
.section .rodata
.globl p_modelo_inteiro_inicio,p_modelo_inteiro_fim
p_modelo_inteiro_inicio:
    sub esp,16
    lea edi,[esp+16]
    mov esi,eax
    test eax,eax
    jns .mag
    neg eax
.mag:
    mov ebx,10
.digito:
    xor edx,edx
    div ebx
    add dl,'0'
    dec edi
    mov [edi],dl
    test eax,eax
    jnz .digito
    test esi,esi
    jns .escrever
    dec edi
    mov byte ptr [edi],'-'
.escrever:
    mov ebx,edi
    lea ecx,[esp+16]
    sub ecx,edi
    mov eax,1
    int 0x80
    add esp,16
    ret
p_modelo_inteiro_fim:
.globl p_modelo_texto_inicio,p_modelo_texto_fim
p_modelo_texto_inicio:
    /* EAX índice literal, EDX tamanho tabela, ESI base, EDI erro. */
    cmp eax,edx
    jae .erro
    lea ebx,[esi+eax]
    sub edx,eax
    xor ecx,ecx
.scan:
    cmp ecx,edx
    jae .erro
    cmp byte ptr [ebx+ecx],0
    je .texto
    inc ecx
    jmp .scan
.texto:
    test ecx,ecx
    jz .ret_texto
    mov esi,ecx
    mov edx,ebx
.texto_parte:
    mov ecx,esi
    cmp ecx,256
    jbe .texto_enviar
    mov ecx,256
.texto_enviar:
    mov ebx,edx
    mov eax,1
    int 0x80
    cmp eax,ecx
    jne .erro
    add edx,ecx
    sub esi,ecx
    jnz .texto_parte
.ret_texto:
    ret
.erro:
    jmp edi
p_modelo_texto_fim:
/* Operações de texto em literais RX e arena privada RW/NX. ABI interna cdecl:
 * op, handle a, handle b, base da tabela RX, tamanho. Retorno >=0/-1/-2.
 * O resolver nunca lê além da tabela nem escreve memória de literais. */
.globl p_modelo_texto_op_inicio,p_modelo_texto_op_fim
p_modelo_texto_op_inicio:
    push ebp
    mov ebp,esp
    sub esp,48
    cmp dword ptr [ebp+8],5
    je .op_int
    cmp dword ptr [ebp+8],7
    je .op_from_real
    mov eax,[ebp+12]
    mov edx,[ebp+20]
    mov ecx,[ebp+24]
    call .op_resolver
    jc .op_erro
    mov [ebp-4],esi
    mov [ebp-8],ecx
    cmp dword ptr [ebp+8],6
    je .op_exibir
    cmp dword ptr [ebp+8],8
    je .op_parse_int
    cmp dword ptr [ebp+8],9
    je .op_parse_real
    cmp dword ptr [ebp+8],0
    jne .op_dois
    mov eax,ecx
    jmp .op_fim
.op_dois:
    mov eax,[ebp+16]
    mov edx,[ebp+20]
    mov ecx,[ebp+24]
    call .op_resolver
    jc .op_erro
    mov [ebp-12],esi
    mov [ebp-16],ecx
    mov eax,[ebp-8]
    cmp dword ptr [ebp+8],4
    je .op_juntar
    cmp dword ptr [ebp+8],3
    je .op_contem
    cmp eax,ecx
    jne .op_dif
    mov esi,[ebp-4]
    mov edi,[ebp-12]
    cld
    repe cmpsb
    sete al
    movzx eax,al
    jmp .op_inverte
.op_dif:
    xor eax,eax
.op_inverte:
    cmp dword ptr [ebp+8],2
    jne .op_fim
    xor eax,1
    jmp .op_fim
.op_contem:
    cmp ecx,eax
    ja .op_falso
    test ecx,ecx
    jz .op_verdade
    sub eax,ecx
    xor ebx,ebx
.op_pos:
    mov esi,[ebp-4]
    add esi,ebx
    mov edi,[ebp-12]
    mov ecx,[ebp-16]
    cld
    repe cmpsb
    je .op_verdade
    inc ebx
    cmp ebx,eax
    jbe .op_pos
.op_falso:
    xor eax,eax
    jmp .op_fim
.op_verdade:
    mov eax,1
    jmp .op_fim
.op_juntar:
    add eax,ecx
    cmp eax,511
    ja .op_arena_erro
    call .op_alocar
    jc .op_arena_erro
    mov esi,[ebp-4]
    mov ecx,[ebp-8]
    cld
    rep movsb
    mov esi,[ebp-12]
    mov ecx,[ebp-16]
    rep movsb
    mov byte ptr [edi],0
    jmp .op_fim
.op_int:
    mov eax,[ebp+12]
    mov ebx,eax
    test eax,eax
    jns .op_int_mag
    neg eax
.op_int_mag:
    lea edi,[ebp-16]
    mov ecx,10
.op_int_digito:
    xor edx,edx
    div ecx
    dec edi
    add dl,'0'
    mov [edi],dl
    test eax,eax
    jnz .op_int_digito
    test ebx,ebx
    jns .op_int_pronto
    dec edi
    mov byte ptr [edi],'-'
.op_int_pronto:
    mov [ebp-4],edi
    lea ecx,[ebp-16]
    sub ecx,edi
    mov [ebp-8],ecx
    call .op_alocar
    jc .op_arena_erro
    mov esi,[ebp-4]
    mov ecx,[ebp-8]
    cld
    rep movsb
    mov byte ptr [edi],0
    jmp .op_fim
/* Copia buffer temporário real formatado pelo modelo numérico.
 * O emissor só passa a região de 20 bytes da própria pilha. */
.op_from_real:
    mov esi,[ebp+12]
    cmp esi,0x40003000
    jb .op_erro
    cmp esi,0x40004000-20
    ja .op_erro
    xor ecx,ecx
.op_real_scan:
    cmp ecx,20
    jae .op_erro
    cmp byte ptr [esi+ecx],0
    je .op_real_pronto
    inc ecx
    jmp .op_real_scan
.op_real_pronto:
    mov [ebp-4],esi
    mov [ebp-8],ecx
    call .op_alocar
    jc .op_arena_erro
    mov esi,[ebp-4]
    mov ecx,[ebp-8]
    cld
    rep movsb
    mov byte ptr [edi],0
    jmp .op_fim
.op_parse_int:
    xor ebx,ebx
.op_int_branco:
    mov dl,[esi]
    cmp dl,' '
    je .op_int_espaco
    cmp dl,9
    jne .op_int_sinal
.op_int_espaco:
    inc esi
    jmp .op_int_branco
.op_int_sinal:
    cmp dl,'-'
    jne .op_int_positivo
    mov ebx,1
    inc esi
    jmp .op_parse_inicio
.op_int_positivo:
    cmp dl,'+'
    jne .op_parse_inicio
    inc esi
.op_parse_inicio:
    xor eax,eax
    xor ecx,ecx
.op_parse_digito:
    movzx edx,byte ptr [esi]
    sub edx,'0'
    cmp edx,9
    ja .op_parse_final
    cmp eax,214748364
    ja .op_conv_erro
    jb .op_parse_acumula
    lea edi,[ebx+7]
    cmp edx,edi
    ja .op_conv_erro
.op_parse_acumula:
    imul eax,eax,10
    add eax,edx
    inc esi
    inc ecx
    jmp .op_parse_digito
.op_parse_final:
    test ecx,ecx
    jz .op_conv_erro
.op_parse_trailer:
    mov dl,[esi]
    cmp dl,' '
    je .op_parse_avanca
    cmp dl,9
    jne .op_parse_termina
.op_parse_avanca:
    inc esi
    jmp .op_parse_trailer
.op_parse_termina:
    test dl,dl
    jnz .op_conv_erro
    test ebx,ebx
    jz .op_parse_grava
    neg eax
.op_parse_grava:
    mov edi,[ebp+28]
    cmp edi,0x40003000
    jb .op_erro
    cmp edi,0x40004000-4
    ja .op_erro
    test edi,3
    jnz .op_erro
    mov [edi],eax
    jmp .op_falso
.op_parse_real:
    mov edi,[ebp+28]
    cmp edi,0x40003000
    jb .op_erro
    cmp edi,0x40004000-4
    ja .op_erro
    test edi,3
    jnz .op_erro
    push edi
    push esi
    call dword ptr [ebp+32] /* modelo real_ler, endereço publicado no RX */
    add esp,8
    test eax,eax
    jz .op_conv_erro
    jmp .op_falso
.op_conv_erro:
    mov eax,-3
    jmp .op_fim
.op_exibir:
    mov edi,ecx
    mov edx,esi
.op_exibir_parte:
    test edi,edi
    jz .op_falso
    mov ecx,edi
    cmp ecx,256
    jbe .op_exibir_envia
    mov ecx,256
.op_exibir_envia:
    mov ebx,edx
    mov eax,1
    int 0x80
    cmp eax,ecx
    jne .op_erro
    add edx,ecx
    sub edi,ecx
    jmp .op_exibir_parte
.op_arena_erro:
    mov eax,-2
    jmp .op_fim
.op_erro:
    mov eax,-1
.op_fim:
    mov esp,ebp
    pop ebp
    ret
.op_resolver:
    cmp eax,0x40010000
    jae .op_dinamico
    cmp eax,ecx
    jae .op_invalido
    lea esi,[edx+eax]
    sub ecx,eax
    jmp .op_scan_inicio
.op_dinamico:
    mov ebx,eax
    and ebx,0xffffffc0
    cmp ebx,0x40010000
    jne .op_invalido
    and eax,63
    bt dword ptr [0x40001ff4],eax
    jnc .op_invalido
    mov edx,dword ptr [0x40001ff0]
    cmp edx,0x40004000
    jb .op_invalido
    cmp edx,0x4000c000
    ja .op_invalido
    test edx,4095
    jnz .op_invalido
    shl eax,9
    lea esi,[edx+eax]
    mov ecx,512
.op_scan_inicio:
    xor edi,edi
.op_scan:
    cmp edi,ecx
    jae .op_invalido
    cmp byte ptr [esi+edi],0
    je .op_resolvido
    inc edi
    jmp .op_scan
.op_resolvido:
    mov ecx,edi
    clc
    ret
.op_invalido:
    stc
    ret
/* Aloca slot livre. Quando lotado, coleta conservadoramente:
 * pilha de usuário ATUAL (todos os frames, inclusive args deste helper),
 * página de dados privada até o cabeçalho da arena. Falsos positivos
 * mantêm slots, nunca liberam um handle realmente alcançável. */
.op_alocar:
    xor ecx,ecx
.op_busca:
    bt dword ptr [0x40001ff4],ecx
    jnc .op_slot
    inc ecx
    cmp ecx,64
    jb .op_busca
    call .op_coletar
    jc .op_invalido
    xor ecx,ecx
    jmp .op_busca
.op_slot:
    mov edx,dword ptr [0x40001ff0]
    cmp edx,0x40004000
    jb .op_invalido
    cmp edx,0x4000c000
    ja .op_invalido
    test edx,4095
    jnz .op_invalido
    bts dword ptr [0x40001ff4],ecx
    mov eax,ecx
    shl ecx,9
    lea edi,[edx+ecx]
    or eax,0x40010000
    /* Limpar todos os bytes antes de reutilizar o slot. */
    push eax
    mov edx,edi
    xor eax,eax
    mov ecx,128
    cld
    rep stosd
    mov edi,edx
    pop eax
    clc
    ret
.op_coletar:
    mov dword ptr [ebp-44],0
    mov dword ptr [ebp-40],0
    mov esi,esp
    cmp esi,0x40003000
    jb .op_invalido
    cmp esi,0x40004000
    jae .op_invalido
    test esi,3
    jnz .op_invalido
    mov edi,0x40004000
    call .op_marcar
    mov esi,0x40001000
    mov edi,0x40001ff0
    call .op_marcar
    mov eax,[ebp-44]
    and dword ptr [0x40001ff4],eax
    mov edx,[ebp-40]
    and dword ptr [0x40001ff8],edx
    mov eax,dword ptr [0x40001ff4]
    and eax,dword ptr [0x40001ff8]
    cmp eax,-1
    je .op_invalido
    clc
    ret
.op_marcar:
    cmp esi,edi
    jae .op_marcado
    mov eax,[esi]
    mov ebx,eax
    and ebx,0xffffffc0
    cmp ebx,0x40010000
    jne .op_proxima_raiz
    and eax,63
    bts dword ptr [ebp-44],eax
.op_proxima_raiz:
    add esi,4
    jmp .op_marcar
.op_marcado:
    ret
p_modelo_texto_op_fim:
.section .note.GNU-stack,"",@progbits
