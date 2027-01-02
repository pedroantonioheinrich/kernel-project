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
.globl p_modelo_texto_resolver
p_modelo_texto_resolver:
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
.globl p_modelo_texto_alocar
p_modelo_texto_alocar:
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
/* Unicode seletivo, só anexado quando o código pede.
 * cdecl: op,a,b,c,base,tamanho,resolver RX,alocar RX.
 * EBP-44/-40 reservados para marcas do GC do alocador compartilhado. */
.globl p_modelo_unicode_inicio,p_modelo_unicode_fim
p_modelo_unicode_inicio:
    push ebp
    mov ebp,esp
    sub esp,64
    mov eax,[ebp+12]
    mov edx,[ebp+24]
    mov ecx,[ebp+28]
    call dword ptr [ebp+32]
    jc .u_erro
    mov [ebp-4],esi
    mov [ebp-8],ecx
    cmp dword ptr [ebp+8],8
    je .u_trocar
    call .u_contar
    jc .u_erro
    mov [ebp-20],eax
    cmp dword ptr [ebp+8],0
    je .u_fim
    cmp dword ptr [ebp+8],3
    je .u_trecho
    cmp dword ptr [ebp+8],11
    je .u_trecho_bytes
    cmp dword ptr [ebp+8],4
    je .u_caso
    cmp dword ptr [ebp+8],5
    je .u_caso
    cmp dword ptr [ebp+8],6
    je .u_aparar
    cmp dword ptr [ebp+8],7
    je .u_repetir
    mov eax,[ebp+16]
    mov edx,[ebp+24]
    mov ecx,[ebp+28]
    call dword ptr [ebp+32]
    jc .u_erro
    mov [ebp-12],esi
    mov [ebp-16],ecx
    call .u_contar
    jc .u_erro
    cmp dword ptr [ebp+8],9
    je .u_partes
    cmp dword ptr [ebp+8],10
    je .u_partes
    mov ecx,[ebp-16]
    test ecx,ecx
    jz .u_verdade
    cmp ecx,[ebp-8]
    ja .u_falso
    mov esi,[ebp-4]
    cmp dword ptr [ebp+8],2
    jne .u_comparar
    add esi,[ebp-8]
    sub esi,ecx
.u_comparar:
    mov edi,[ebp-12]
    cld
    repe cmpsb
    sete al
    movzx eax,al
    jmp .u_fim
.u_trecho:
    mov eax,[ebp+16]
    mov edx,[ebp+20]
    test eax,eax
    js .u_erro
    test edx,edx
    js .u_erro
    add edx,eax
    jc .u_erro
    cmp edx,[ebp-20]
    ja .u_erro
    mov esi,[ebp-4]
    mov ecx,[ebp-8]
    mov [ebp-24],eax
    call .u_avancar
    mov [ebp-28],esi
    mov eax,[ebp+20]
    mov [ebp-24],eax
    call .u_avancar
    sub esi,[ebp-28]
    mov [ebp-32],esi
    jmp .u_copiar
/* Recorte por bytes do mock FS, após validação UTF-8 integral.
 * Mesmo contrato do p_fs_texto_trecho: offset em fronteira, max <=511,
 * termina sem quebrar caractere; max positivo sem progresso é erro. */
.u_trecho_bytes:
    mov eax,[ebp+16]
    cmp eax,[ebp-8]
    ja .u_erro
    mov edx,[ebp+20]
    cmp edx,511
    ja .u_erro
    mov esi,[ebp-4]
    add esi,eax
    mov [ebp-28],esi
    cmp eax,[ebp-8]
    je .u_bytes_vazio
    movzx ebx,byte ptr [esi]
    and ebx,0xc0
    cmp ebx,0x80
    je .u_erro
    test edx,edx
    jz .u_bytes_vazio
    add edx,eax
    cmp edx,[ebp-8]
    jbe .u_bytes_limite
    mov edx,[ebp-8]
.u_bytes_limite:
    cmp edx,[ebp-8]
    je .u_bytes_fim
    mov esi,[ebp-4]
.u_bytes_recua:
    movzx ebx,byte ptr [esi+edx]
    and ebx,0xc0
    cmp ebx,0x80
    jne .u_bytes_fim
    dec edx
    jmp .u_bytes_recua
.u_bytes_fim:
    sub edx,eax
    jz .u_erro
    mov [ebp-32],edx
    jmp .u_copiar
.u_bytes_vazio:
    mov dword ptr [ebp-32],0
    jmp .u_copiar
.u_avancar:
    cmp dword ptr [ebp-24],0
    je .u_avancou
    call .u_passo
    add esi,eax
    sub ecx,eax
    dec dword ptr [ebp-24]
    jmp .u_avancar
.u_avancou:
    ret
.u_aparar:
    mov esi,[ebp-4]
    mov edi,esi
    add edi,[ebp-8]
.u_ini:
    cmp esi,edi
    jae .u_trim_pronto
    mov al,[esi]
    call .u_branco
    jnc .u_fim_trim
    inc esi
    jmp .u_ini
.u_fim_trim:
    cmp esi,edi
    jae .u_trim_pronto
    mov al,[edi-1]
    call .u_branco
    jnc .u_trim_pronto
    dec edi
    jmp .u_fim_trim
.u_trim_pronto:
    mov [ebp-28],esi
    sub edi,esi
    mov [ebp-32],edi
.u_copiar:
    call dword ptr [ebp+36]
    jc .u_arena
    mov esi,[ebp-28]
    mov ecx,[ebp-32]
    cld
    rep movsb
    mov byte ptr [edi],0
    jmp .u_fim
.u_branco:
    cmp al,' '
    je .u_sim_branco
    cmp al,9
    je .u_sim_branco
    cmp al,10
    je .u_sim_branco
    cmp al,13
    je .u_sim_branco
    clc
    ret
.u_sim_branco:
    stc
    ret
.u_repetir:
    mov ebx,[ebp+16]
    test ebx,ebx
    js .u_erro
    mov eax,[ebp-8]
    mul ebx
    test edx,edx
    jnz .u_arena
    cmp eax,511
    ja .u_arena
    test eax,eax
    jz .u_vazio
    mov [ebp-24],ebx
    call dword ptr [ebp+36]
    jc .u_arena
.u_repete:
    mov esi,[ebp-4]
    mov ecx,[ebp-8]
    cld
    rep movsb
    dec dword ptr [ebp-24]
    jnz .u_repete
    mov byte ptr [edi],0
    jmp .u_fim
.u_vazio:
    call dword ptr [ebp+36]
    jc .u_arena
    mov byte ptr [edi],0
    jmp .u_fim
.u_caso:
    call dword ptr [ebp+36]
    jc .u_arena
    mov [ebp-48],eax
    mov [ebp-28],edi
    mov esi,[ebp-4]
    mov ecx,[ebp-8]
    cld
    rep movsb
    mov byte ptr [edi],0
    mov esi,[ebp-28]
    mov ecx,[ebp-8]
.u_caso_loop:
    test ecx,ecx
    jz .u_caso_fim
    mov al,[esi]
    cmp al,0xc3
    je .u_latino
    cmp dword ptr [ebp+8],4
    jne .u_minus_ascii
    cmp al,'a'
    jb .u_caso_prox
    cmp al,'z'
    ja .u_caso_prox
    sub byte ptr [esi],32
    jmp .u_caso_prox
.u_minus_ascii:
    cmp al,'A'
    jb .u_caso_prox
    cmp al,'Z'
    ja .u_caso_prox
    add byte ptr [esi],32
    jmp .u_caso_prox
.u_latino:
    mov al,[esi+1]
    cmp dword ptr [ebp+8],4
    jne .u_minus_latino
    cmp al,0xa0
    jb .u_latino_prox
    cmp al,0xbe
    ja .u_latino_prox
    cmp al,0xb7
    je .u_latino_prox
    sub byte ptr [esi+1],32
    jmp .u_latino_prox
.u_minus_latino:
    cmp al,0x80
    jb .u_latino_prox
    cmp al,0x9e
    ja .u_latino_prox
    cmp al,0x97
    je .u_latino_prox
    add byte ptr [esi+1],32
.u_latino_prox:
    inc esi
    dec ecx
.u_caso_prox:
    inc esi
    dec ecx
    jmp .u_caso_loop
.u_caso_fim:
    mov eax,[ebp-48]
    jmp .u_fim
/* Match bytes at position, bounded by remaining haystack.
 * CF=1 if full nonempty needle matches; ESI/EDI/ECX are volatile. */
.u_match:
    cmp ecx,[ebp-16]
    jb .u_sem_match
    mov edi,[ebp-12]
    mov ecx,[ebp-16]
    cld
    repe cmpsb
    jne .u_sem_match
    stc
    ret
.u_sem_match:
    clc
    ret
.u_partes:
    cmp dword ptr [ebp-16],0
    je .u_erro
    cmp dword ptr [ebp+8],10
    jne .u_part_ini
    cmp dword ptr [ebp+20],0
    jl .u_erro
.u_part_ini:
    mov dword ptr [ebp-24],0 /* posição */
    mov dword ptr [ebp-28],0 /* início da parte */
    mov dword ptr [ebp-32],0 /* índice da parte */
.u_part_loop:
    mov eax,[ebp-24]
    cmp eax,[ebp-8]
    je .u_part_delim
    mov esi,[ebp-4]
    add esi,eax
    mov ecx,[ebp-8]
    sub ecx,eax
    call .u_match
    jc .u_part_delim
    inc dword ptr [ebp-24]
    jmp .u_part_loop
.u_part_delim:
    cmp dword ptr [ebp+8],10
    jne .u_part_proxima
    mov eax,[ebp-32]
    cmp eax,[ebp+20]
    jne .u_part_proxima
    mov eax,[ebp-24]
    sub eax,[ebp-28]
    mov [ebp-32],eax
    mov eax,[ebp-4]
    add [ebp-28],eax
    jmp .u_copiar
.u_part_proxima:
    inc dword ptr [ebp-32]
    mov eax,[ebp-24]
    cmp eax,[ebp-8]
    je .u_part_fim
    add eax,[ebp-16]
    mov [ebp-24],eax
    mov [ebp-28],eax
    jmp .u_part_loop
.u_part_fim:
    cmp dword ptr [ebp+8],9
    jne .u_erro
    mov eax,[ebp-32]
    jmp .u_fim
.u_trocar:
    mov eax,[ebp+16]
    mov edx,[ebp+24]
    mov ecx,[ebp+28]
    call dword ptr [ebp+32]
    jc .u_erro
    test ecx,ecx
    jz .u_erro
    mov [ebp-12],esi
    mov [ebp-16],ecx
    mov eax,[ebp+20]
    mov edx,[ebp+24]
    mov ecx,[ebp+28]
    call dword ptr [ebp+32]
    jc .u_erro
    mov [ebp-52],esi
    mov [ebp-56],ecx
    mov dword ptr [ebp-24],0
    mov dword ptr [ebp-32],0
.u_trocar_medir:
    mov eax,[ebp-24]
    cmp eax,[ebp-8]
    jae .u_trocar_alocar
    mov esi,[ebp-4]
    add esi,eax
    mov ecx,[ebp-8]
    sub ecx,eax
    call .u_match
    jnc .u_trocar_um
    mov eax,[ebp-16]
    add [ebp-24],eax
    mov eax,[ebp-56]
    add [ebp-32],eax
    jmp .u_trocar_limite
.u_trocar_um:
    inc dword ptr [ebp-24]
    inc dword ptr [ebp-32]
.u_trocar_limite:
    cmp dword ptr [ebp-32],511
    ja .u_arena
    jmp .u_trocar_medir
.u_trocar_alocar:
    call dword ptr [ebp+36]
    jc .u_arena
    mov [ebp-48],eax
    mov [ebp-28],edi
    mov dword ptr [ebp-24],0
.u_trocar_copiar:
    mov eax,[ebp-24]
    cmp eax,[ebp-8]
    jae .u_trocar_fim
    mov esi,[ebp-4]
    add esi,eax
    mov ecx,[ebp-8]
    sub ecx,eax
    call .u_match
    jnc .u_trocar_byte
    mov eax,[ebp-16]
    add [ebp-24],eax
    mov esi,[ebp-52]
    mov ecx,[ebp-56]
    mov edi,[ebp-28]
    cld
    rep movsb
    mov [ebp-28],edi
    jmp .u_trocar_copiar
.u_trocar_byte:
    mov esi,[ebp-4]
    add esi,[ebp-24]
    mov edi,[ebp-28]
    mov al,[esi]
    mov [edi],al
    inc dword ptr [ebp-24]
    inc dword ptr [ebp-28]
    jmp .u_trocar_copiar
.u_trocar_fim:
    mov edi,[ebp-28]
    mov byte ptr [edi],0
    mov eax,[ebp-48]
    jmp .u_fim
.u_verdade:
    mov eax,1
    jmp .u_fim
.u_falso:
    xor eax,eax
    jmp .u_fim
.u_arena:
    mov eax,-2
    jmp .u_fim
.u_erro:
    mov eax,-4
.u_fim:
    mov esp,ebp
    pop ebp
    ret
/* Valida UTF-8, rejeita overlong, surrogates e pontos > U+10FFFF. */
.globl p_modelo_unicode_contar
p_modelo_unicode_contar:
.u_contar:
    cmp ecx,511
    ja .u_invalido
    mov dword ptr [ebp-24],0
.u_conta:
    test ecx,ecx
    jz .u_total
    call .u_passo
    test eax,eax
    jz .u_invalido
    add esi,eax
    sub ecx,eax
    inc dword ptr [ebp-24]
    jmp .u_conta
.u_total:
    mov eax,[ebp-24]
    clc
    ret
.u_invalido:
    stc
    ret
.u_passo:
    test ecx,ecx
    jz .u_passo_falha
    movzx ebx,byte ptr [esi]
    mov eax,1
    cmp ebx,128
    jb .u_passo_ok
    cmp ebx,0xc2
    jb .u_passo_falha
    mov eax,2
    cmp ebx,0xdf
    jbe .u_mult
    mov eax,3
    cmp ebx,0xef
    jbe .u_mult
    mov eax,4
    cmp ebx,0xf4
    ja .u_passo_falha
.u_mult:
    cmp eax,ecx
    ja .u_passo_falha
    movzx edx,byte ptr [esi+1]
    cmp edx,0x80
    jb .u_passo_falha
    cmp edx,0xbf
    ja .u_passo_falha
    cmp ebx,0xe0
    jne .u_ed
    cmp edx,0xa0
    jb .u_passo_falha
.u_ed:
    cmp ebx,0xed
    jne .u_f0
    cmp edx,0xa0
    jae .u_passo_falha
.u_f0:
    cmp ebx,0xf0
    jne .u_f4
    cmp edx,0x90
    jb .u_passo_falha
.u_f4:
    cmp ebx,0xf4
    jne .u_continuacao
    cmp edx,0x90
    jae .u_passo_falha
.u_continuacao:
    mov edi,2
.u_cont:
    cmp edi,eax
    jae .u_passo_ok
    movzx edx,byte ptr [esi+edi]
    and edx,0xc0
    cmp edx,0x80
    jne .u_passo_falha
    inc edi
    jmp .u_cont
.u_passo_ok:
    ret
.u_passo_falha:
    xor eax,eax
    ret
p_modelo_unicode_fim:
/* Serviços de arquivos BRX privados. cdecl: op,a,b,c,base,tamanho,
 * resolver RX, alocar RX, saída escalar/handle. Retorna 0/-1/-2.
 * Nunca aceita caminho de host; identidade e nomes são conferidos pelo kernel.
 * EBP-44/-40 reservados à coleta conservadora compartilhada. */
.globl p_modelo_fs_inicio,p_modelo_fs_fim
p_modelo_fs_inicio:
    push ebp
    mov ebp,esp
    sub esp,80
    mov edi,[ebp+40]
    cmp edi,0x40003000
    jb .fs_erro
    cmp edi,0x40004000-4
    ja .fs_erro
    test edi,3
    jnz .fs_erro
    cmp dword ptr [ebp+8],4
    je .fs_listar
    mov eax,[ebp+12]
    mov edx,[ebp+24]
    mov ecx,[ebp+28]
    call dword ptr [ebp+32]
    jc .fs_erro
    mov [ebp-4],esi /* nome */
    cmp dword ptr [ebp+8],0
    je .fs_existe
    cmp dword ptr [ebp+8],1
    je .fs_tamanho
    cmp dword ptr [ebp+8],2
    je .fs_ler
    cmp dword ptr [ebp+8],5
    je .fs_remover
    cmp dword ptr [ebp+8],8
    je .fs_trecho
    mov eax,[ebp+16]
    mov edx,[ebp+24]
    mov ecx,[ebp+28]
    call dword ptr [ebp+32]
    jc .fs_erro
    mov [ebp-8],esi /* texto ou destino */
    mov [ebp-12],ecx
    cmp dword ptr [ebp+8],6
    je .fs_renomear
    cmp ecx,511
    ja .fs_erro
    cmp dword ptr [ebp+8],7
    je .fs_anexar
    jmp .fs_escrever
.fs_existe:
    mov ebx,[ebp-4]
    mov ecx,1
    mov eax,64
    int 0x80
    cmp eax,-2
    je .fs_falso
    test eax,eax
    js .fs_erro
    mov ebx,eax
    mov eax,69
    int 0x80
    test eax,eax
    jnz .fs_erro
    mov eax,1
    jmp .fs_resultado
.fs_falso:
    xor eax,eax
    jmp .fs_resultado
.fs_tamanho:
    mov ebx,[ebp-4]
    mov eax,86
    int 0x80
    jmp .fs_resultado
.fs_remover:
    mov ebx,[ebp-4]
    mov eax,83
    int 0x80
    jmp .fs_resultado
.fs_renomear:
    mov ebx,[ebp-4]
    mov ecx,[ebp-8]
    mov eax,84
    int 0x80
    jmp .fs_resultado
.fs_anexar:
    mov ebx,[ebp-4]
    mov ecx,[ebp-8]
    mov edx,[ebp-12]
    mov eax,85
    int 0x80
    jmp .fs_resultado
.fs_ler:
    mov ebx,[ebp-4]
    mov ecx,1
    mov eax,64
    int 0x80
    test eax,eax
    js .fs_erro
    mov [ebp-16],eax /* descritor snapshot */
    mov ebx,eax
    mov eax,68
    int 0x80
    cmp eax,511
    ja .fs_abortar
    mov [ebp-20],eax /* tamanho válido unsigned */
    call dword ptr [ebp+36]
    jc .fs_abortar_arena
    mov [ebp-48],eax /* handle final */
    mov [ebp-28],edi /* buffer privado */
    mov dword ptr [ebp-24],0 /* offset */
.fs_ler_loop:
    mov edx,[ebp-20]
    sub edx,[ebp-24]
    jz .fs_validar_texto
    mov eax,256
    cmp edx,eax
    cmova edx,eax
    mov [ebp-32],edx
    mov ecx,[ebp-28]
    add ecx,[ebp-24]
    mov ebx,[ebp-16]
    mov eax,65
    int 0x80
    cmp eax,[ebp-32]
    jne .fs_abortar
    add [ebp-24],eax
    jmp .fs_ler_loop
.fs_validar_texto:
    mov edi,[ebp-28]
    mov ecx,[ebp-20]
    test ecx,ecx
    jz .fs_terminar_texto
    xor eax,eax
    cld
    repne scasb
    je .fs_abortar
.fs_terminar_texto:
    mov edi,[ebp-28]
    add edi,[ebp-20]
    mov byte ptr [edi],0
    mov ebx,[ebp-16]
    mov eax,69
    int 0x80
    test eax,eax
    jnz .fs_abortar
    mov eax,[ebp-48]
    jmp .fs_resultado
.fs_escrever:
    mov ebx,[ebp-4]
    mov ecx,2
    mov eax,64
    int 0x80
    test eax,eax
    js .fs_erro
    mov [ebp-16],eax
    mov dword ptr [ebp-24],0
.fs_grava_loop:
    mov edx,[ebp-12]
    sub edx,[ebp-24]
    jz .fs_confirmar
    mov eax,256
    cmp edx,eax
    cmova edx,eax
    mov [ebp-32],edx
    mov ecx,[ebp-8]
    add ecx,[ebp-24]
    mov ebx,[ebp-16]
    mov eax,66
    int 0x80
    cmp eax,[ebp-32]
    jne .fs_abortar
    add [ebp-24],eax
    jmp .fs_grava_loop
.fs_confirmar:
    mov ebx,[ebp-16]
    mov eax,69
    int 0x80
    test eax,eax
    jnz .fs_abortar
    xor eax,eax
    jmp .fs_resultado
.fs_listar:
    call dword ptr [ebp+36]
    jc .fs_arena
    mov [ebp-48],eax
    mov ebx,edi
    mov ecx,512
    mov eax,82
    int 0x80
    cmp eax,511
    ja .fs_erro
    mov eax,[ebp-48]
    jmp .fs_resultado
.fs_trecho:
    mov eax,[ebp+16]
    test eax,eax
    js .fs_erro
    mov [ebp-72],eax
    mov eax,[ebp+20]
    cmp eax,511
    ja .fs_erro
    mov [ebp-68],eax
    call dword ptr [ebp+36]
    jc .fs_arena
    mov [ebp-48],eax
    mov [ebp-64],edi
    mov ebx,[ebp-4]
    lea ecx,[ebp-72]
    mov eax,87
    int 0x80
    cmp eax,511
    ja .fs_erro
    mov eax,[ebp-48]
    jmp .fs_resultado
.fs_abortar_arena:
    mov ebx,[ebp-16]
    mov eax,70
    int 0x80
    jmp .fs_arena
.fs_abortar:
    mov ebx,[ebp-16]
    mov eax,70
    int 0x80
    jmp .fs_erro
.fs_arena:
    mov eax,-2
    jmp .fs_fim
.fs_erro:
    mov eax,-1
    jmp .fs_fim
.fs_resultado:
    mov edi,[ebp+40]
    mov [edi],eax
    xor eax,eax
.fs_fim:
    mov esp,ebp
    pop ebp
    ret
p_modelo_fs_fim:
/* IPC nativo; cdecl op,a,b,base,n,resolver,alocar,contar,saida.
 * Dados privados: status 4072, origem 4076. Buffer máximo 128 bytes.
 * EBP-24 reservado ao validador UTF8 e -44/-40 ao coletor. */
.globl p_modelo_ipc_inicio,p_modelo_ipc_fim
p_modelo_ipc_inicio:
    push ebp
    mov ebp,esp
    sub esp,208
    mov edi,[ebp+40]
    cmp edi,0x40003000
    jb .ip_erro
    cmp edi,0x40003ffc
    ja .ip_erro
    test edi,3
    jnz .ip_erro
    mov eax,[ebp+8]
    cmp eax,6
    je .ip_fechar
    cmp eax,4
    jae .ip_receber
    cmp eax,2
    jb .ip_nome
    mov eax,[ebp+16]
    call .ip_resolver
    jc .ip_erro
    test ecx,ecx
    jz .ip_invalido
    cmp dword ptr [ebp+12],0
    jle .ip_invalido
    cmp dword ptr [ebp+8],3
    je .ip_hex
    cmp ecx,128
    ja .ip_invalido
    mov [ebp-4],esi
    mov [ebp-8],ecx
    call .ip_texto
    jc .ip_invalido
    mov ecx,[ebp-4]
    mov edx,[ebp-8]
    jmp .ip_enviar
.ip_hex:
    cmp ecx,256
    ja .ip_invalido
    test ecx,1
    jnz .ip_invalido
    shr ecx,1
    mov [ebp-8],ecx
    lea edi,[ebp-208]
.ip_hex_loop:
    movzx eax,byte ptr [esi]
    call .ip_dig
    jc .ip_invalido
    shl eax,4
    mov ebx,eax
    movzx eax,byte ptr [esi+1]
    call .ip_dig
    jc .ip_invalido
    or eax,ebx
    stosb
    add esi,2
    loop .ip_hex_loop
    lea ecx,[ebp-208]
    mov edx,[ebp-8]
.ip_enviar:
    mov ebx,[ebp+12]
    mov eax,22
    int 0x80
    jmp .ip_status
.ip_nome:
    mov eax,[ebp+12]
    call .ip_resolver
    jc .ip_erro
    mov ebx,esi
    mov eax,[ebp+8]
    add eax,20
    int 0x80
    jmp .ip_status
.ip_fechar:
    mov eax,24
    int 0x80
.ip_status:
    mov [0x40001fe8],eax
    jmp .ip_resultado
.ip_invalido:
    mov eax,-22
    jmp .ip_status
.ip_receber:
    mov dword ptr [0x40001fec],0
    mov dword ptr [ebp-12],0
    lea ebx,[ebp-208]
    mov ecx,128
    lea edx,[ebp-12]
    mov eax,23
    int 0x80
    mov [0x40001fe8],eax
    mov dword ptr [ebp-8],0
    test eax,eax
    jle .ip_alocar
    cmp eax,128
    ja .ip_recebe_invalido
    mov [ebp-8],eax
    cmp dword ptr [ebp+8],5
    je .ip_origem
    mov ecx,eax
    lea esi,[ebp-208]
    call .ip_texto
    jc .ip_recebe_invalido
.ip_origem:
    mov eax,[ebp-12]
    mov [0x40001fec],eax
    jmp .ip_alocar
.ip_recebe_invalido:
    mov dword ptr [0x40001fe8],-22
    mov dword ptr [ebp-8],0
.ip_alocar:
    call dword ptr [ebp+32]
    jc .ip_arena
    mov [ebp-16],eax
    lea esi,[ebp-208]
    mov ecx,[ebp-8]
    cmp dword ptr [ebp+8],5
    jne .ip_copiar
    test ecx,ecx
    jz .ip_fim_texto
.ip_hex_saida:
    movzx eax,byte ptr [esi]
    shr eax,4
    call .ip_hexchar
    stosb
    lodsb
    and eax,15
    call .ip_hexchar
    stosb
    loop .ip_hex_saida
    jmp .ip_fim_texto
.ip_copiar:
    cld
    rep movsb
.ip_fim_texto:
    mov byte ptr [edi],0
    mov eax,[ebp-16]
.ip_resultado:
    mov edi,[ebp+40]
    mov [edi],eax
    xor eax,eax
    jmp .ip_fim
.ip_arena:
    mov eax,-2
    jmp .ip_fim
.ip_erro:
    mov eax,-1
.ip_fim:
    mov esp,ebp
    pop ebp
    ret
.ip_resolver:
    mov edx,[ebp+20]
    mov ecx,[ebp+24]
    call dword ptr [ebp+28]
    ret
.ip_texto:
    /* Controles proibidos, exceto TAB, LF, CR; UTF-8 estrito. */
    xor edi,edi
.ip_controle:
    cmp edi,ecx
    jae .ip_utf8
    mov al,[esi+edi]
    cmp al,127
    je .ip_texto_ruim
    cmp al,32
    jae .ip_prox
    cmp al,9
    je .ip_prox
    cmp al,10
    je .ip_prox
    cmp al,13
    jne .ip_texto_ruim
.ip_prox:
    inc edi
    jmp .ip_controle
.ip_utf8:
    call dword ptr [ebp+36]
    ret
.ip_texto_ruim:
    stc
    ret
.ip_dig:
    sub eax,'0'
    cmp eax,9
    jbe .ip_dig_ok
    add eax,'0'
    or eax,32
    sub eax,'a'
    cmp eax,5
    ja .ip_dig_ruim
    add eax,10
.ip_dig_ok:
    clc
    ret
.ip_dig_ruim:
    stc
    ret
.ip_hexchar:
    add al,'0'
    cmp al,'9'
    jbe .ip_char_ok
    add al,39
.ip_char_ok:
    ret
p_modelo_ipc_fim:
/* Args P: syscall 71 (ASCII, 127 bytes), gramática de aspas e
 * escapes equivalente ao parser P, máximo 9 tokens de 95 bytes.
 * Op 0 contar; 1 obter (0 = nome BRX via 81); 2 ambiente (76).
 * cdecl: op,a,base,n,resolver,alocar,saida. Saída negativa é erro.
 * -44/-40 reservados ao GC. Buffers de entrada128/selecionado96. */
.globl p_modelo_args_inicio,p_modelo_args_fim
p_modelo_args_inicio:
    push ebp
    mov ebp,esp
    sub esp,288
    mov edi,[ebp+32]
    cmp edi,0x40003000
    jb .pa_erro
    cmp edi,0x40003ffc
    ja .pa_erro
    test edi,3
    jnz .pa_erro
    cmp dword ptr [ebp+8],2
    je .pa_ambiente
    cmp dword ptr [ebp+12],9
    ja .pa_erro
    lea ebx,[ebp-288]
    mov ecx,128
    mov eax,71
    int 0x80
    cmp eax,127
    ja .pa_erro
    lea esi,[ebp-288]
    mov dword ptr [ebp-4],0
    mov byte ptr [ebp-160],0
.pa_pular:
    mov al,[esi]
    test al,al
    jz .pa_analisado
    cmp al,32
    je .pa_espaco
    cmp al,9
    jne .pa_token
.pa_espaco:
    inc esi
    jmp .pa_pular
.pa_token:
    inc dword ptr [ebp-4]
    cmp dword ptr [ebp-4],9
    ja .pa_erro
    mov dword ptr [ebp-8],0
    mov byte ptr [ebp-12],0
.pa_char:
    mov al,[esi]
    test al,al
    jz .pa_token_fim
    cmp byte ptr [ebp-12],0
    jne .pa_consume
    cmp al,32
    je .pa_token_fim
    cmp al,9
    je .pa_token_fim
.pa_consume:
    inc esi
    cmp al,92
    jne .pa_aspas
    cmp byte ptr [ebp-12],39
    je .pa_gravar
    mov al,[esi]
    test al,al
    jz .pa_erro
    inc esi
    jmp .pa_gravar
.pa_aspas:
    cmp al,39
    je .pa_quote
    cmp al,34
    jne .pa_gravar
.pa_quote:
    cmp byte ptr [ebp-12],0
    jne .pa_fecha
    mov [ebp-12],al
    jmp .pa_char
.pa_fecha:
    cmp [ebp-12],al
    jne .pa_gravar
    mov byte ptr [ebp-12],0
    jmp .pa_char
.pa_gravar:
    mov ecx,[ebp-8]
    cmp ecx,95
    jae .pa_erro
    mov edx,[ebp-4]
    cmp edx,[ebp+12]
    jne .pa_incrementar
    mov [ebp+ecx-160],al
.pa_incrementar:
    inc dword ptr [ebp-8]
    jmp .pa_char
.pa_token_fim:
    cmp byte ptr [ebp-12],0
    jne .pa_erro
    mov edx,[ebp-4]
    cmp edx,[ebp+12]
    jne .pa_pular
    mov ecx,[ebp-8]
    mov byte ptr [ebp+ecx-160],0
    jmp .pa_pular
.pa_analisado:
    mov eax,[ebp-4]
    cmp dword ptr [ebp+8],0
    je .pa_resultado
    cmp [ebp+12],eax
    ja .pa_erro
    cmp dword ptr [ebp+12],0
    jne .pa_copiar
    lea ebx,[ebp-160]
    mov ecx,25
    mov eax,81
    int 0x80
    cmp eax,24
    ja .pa_erro
.pa_copiar:
    call dword ptr [ebp+28]
    jc .pa_arena
    lea esi,[ebp-160]
    mov [ebp-16],eax
.pa_copiar_loop:
    lodsb
    stosb
    test al,al
    jnz .pa_copiar_loop
    mov eax,[ebp-16]
    jmp .pa_resultado
.pa_ambiente:
    mov eax,[ebp+12]
    mov edx,[ebp+16]
    mov ecx,[ebp+20]
    call dword ptr [ebp+24]
    jc .pa_erro
    mov byte ptr [ebp-160],0
    test ecx,ecx
    jz .pa_copiar
    cmp ecx,31
    ja .pa_copiar
    mov ebx,esi
    lea ecx,[ebp-160]
    mov edx,96
    mov eax,76
    int 0x80
    cmp eax,95
    jbe .pa_copiar
    mov byte ptr [ebp-160],0
    jmp .pa_copiar
.pa_resultado:
    mov edi,[ebp+32]
    mov [edi],eax
    xor eax,eax
    jmp .pa_fim
.pa_arena:
    mov eax,-2
    jmp .pa_fim
.pa_erro:
    mov eax,-1
.pa_fim:
    mov esp,ebp
    pop ebp
    ret
p_modelo_args_fim:
/* JSON validar/tamanho/existe/obter/indice: UTF-8 estrito, 511 bytes,
 * 16 níveis, procura por chave decodificada e duplicata recusada.
 * cdecl op,doc,key/idx,base,n,resolver,contar,alocar,saida.
 * Retorna 0 ou -1..-6; EBP-4 fim, -24 UTF8, -44/-40 GC.
 * Buffer privado 512 para chave decodificada, sem ponteiro host. */
.globl p_modelo_json_inicio,p_modelo_json_fim
p_modelo_json_inicio:
    push ebp
    mov ebp,esp
    sub esp,640
    mov edi,[ebp+40]
    cmp edi,0x40003000
    jb .j_erro
    cmp edi,0x40003ffc
    ja .j_erro
    test edi,3
    jnz .j_erro
    mov eax,[ebp+12]
    mov edx,[ebp+20]
    mov ecx,[ebp+24]
    call dword ptr [ebp+28]
    jc .j_erro
    cmp dword ptr [ebp+8],4
    jne .j_tam_doc
    cmp dword ptr [ebp+16],0
    jl .j_ausente
.j_tam_doc:
    cmp ecx,511
    ja .j_invalido
    mov [ebp-8],esi
    lea eax,[esi+ecx]
    mov [ebp-4],eax
    call dword ptr [ebp+32]
    jc .j_invalido
    mov esi,[ebp-8]
    call .j_branco
    mov [ebp-8],esi
    xor eax,eax
    call .j_valor
    jc .j_invalido
    push eax
    call .j_branco
    pop eax
    cmp esi,[ebp-4]
    jne .j_invalido
    mov [ebp-12],ecx
    cmp dword ptr [ebp+8],0
    je .j_sim
    cmp dword ptr [ebp+8],1
    jne .j_busca
    test eax,eax
    jz .j_tipo
    mov eax,ecx
    jmp .j_resultado
.j_busca:
    cmp dword ptr [ebp+8],4
    je .j_array
    cmp eax,1
    jne .j_tipo
    mov eax,[ebp+16]
    mov edx,[ebp+20]
    mov ecx,[ebp+24]
    call dword ptr [ebp+28]
    jc .j_erro
    mov [ebp-48],esi
    mov [ebp-52],ecx
    mov esi,[ebp-8]
    inc esi
    mov dword ptr [ebp-20],0
    mov dword ptr [ebp-28],0
.j_campo_loop:
    mov eax,[ebp-20]
    cmp eax,[ebp-12]
    jae .j_campo_fim
    call .j_branco
    lea edi,[ebp-640]
    call .j_decode
    jc .j_erro
    mov dword ptr [ebp-76],0
    cmp dword ptr [ebp-64],0
    jne .j_campo_valor
    lea eax,[ebp-640]
    mov ecx,edi
    sub ecx,eax
    cmp ecx,[ebp-52]
    jne .j_campo_valor
    push esi
    mov esi,eax
    mov edi,[ebp-48]
    cld
    repe cmpsb
    pop esi
    jne .j_campo_valor
    mov dword ptr [ebp-76],1
.j_campo_valor:
    call .j_branco
    inc esi /* dois-pontos validado */
    call .j_branco
    mov [ebp-56],esi
    mov eax,1
    call .j_valor
    jc .j_erro
    cmp dword ptr [ebp-76],0
    je .j_campo_prox
    inc dword ptr [ebp-28]
    cmp dword ptr [ebp-28],1
    ja .j_dup
    mov eax,[ebp-56]
    mov [ebp-32],eax
    mov [ebp-36],esi
.j_campo_prox:
    inc dword ptr [ebp-20]
    call .j_branco
    inc esi /* vírgula ou fechamento; contagem termina laço */
    jmp .j_campo_loop
.j_campo_fim:
    cmp dword ptr [ebp-28],0
    je .j_ausente
    cmp dword ptr [ebp+8],2
    je .j_sim
    jmp .j_copiar_valor
.j_array:
    cmp eax,2
    jne .j_tipo
    mov eax,[ebp+16]
    cmp eax,[ebp-12]
    jae .j_ausente
    mov esi,[ebp-8]
    inc esi
    mov dword ptr [ebp-20],0
.j_array_loop:
    call .j_branco
    mov [ebp-32],esi
    mov eax,1
    call .j_valor
    jc .j_erro
    mov [ebp-36],esi
    mov eax,[ebp-20]
    cmp eax,[ebp+16]
    je .j_copiar_valor
    inc dword ptr [ebp-20]
    call .j_branco
    inc esi
    jmp .j_array_loop
.j_copiar_valor:
    call dword ptr [ebp+36]
    jc .j_arena
    mov [ebp-72],eax
    mov esi,[ebp-32]
    cmp byte ptr [esi],34
    je .j_valor_string
    mov ecx,[ebp-36]
    sub ecx,esi
    cmp ecx,511
    ja .j_texto
    cld
    rep movsb
    mov byte ptr [edi],0
    jmp .j_handle
.j_valor_string:
    call .j_decode
    jc .j_texto
    cmp dword ptr [ebp-64],0
    jne .j_texto
.j_handle:
    mov eax,[ebp-72]
    jmp .j_resultado
.j_sim:
    mov eax,1
    jmp .j_resultado
.j_invalido:
    cmp dword ptr [ebp+8],0
    jne .j_erro
    xor eax,eax
.j_resultado:
    mov edi,[ebp+40]
    mov [edi],eax
    xor eax,eax
    jmp .j_fim
.j_tipo:
    mov eax,-2
    jmp .j_fim
.j_ausente:
    cmp dword ptr [ebp+8],2
    jne .j_ausente_erro
    xor eax,eax
    jmp .j_resultado
.j_ausente_erro:
    mov eax,-3
    jmp .j_fim
.j_dup:
    mov eax,-4
    jmp .j_fim
.j_texto:
    mov eax,-5
    jmp .j_fim
.j_arena:
    mov eax,-6
    jmp .j_fim
.j_erro:
    mov eax,-1
.j_fim:
    mov esp,ebp
    pop ebp
    ret
/* Decodifica cadeia JSON já validada, em buffer de 512 bytes.
 * ESI cursor, EDI saída, -64 marca NUL escapado, -68 limite.
 * O byte NUL terminador não faz parte do comprimento. */
.j_decode:
    mov dword ptr [ebp-64],0
    lea eax,[edi+511]
    mov [ebp-68],eax
    cmp esi,[ebp-4]
    jae .j_dec_bad
    cmp byte ptr [esi],34
    jne .j_dec_bad
    inc esi
.j_dec_loop:
    cmp esi,[ebp-4]
    jae .j_dec_bad
    lodsb
    cmp al,34
    je .j_dec_fim
    cmp al,92
    jne .j_dec_byte
    cmp esi,[ebp-4]
    jae .j_dec_bad
    lodsb
    cmp al,'u'
    je .j_dec_unicode
    cmp al,'b'
    jne .j_dec_f
    mov al,8
    jmp .j_dec_byte
.j_dec_f:
    cmp al,'f'
    jne .j_dec_n
    mov al,12
    jmp .j_dec_byte
.j_dec_n:
    cmp al,'n'
    jne .j_dec_r
    mov al,10
    jmp .j_dec_byte
.j_dec_r:
    cmp al,'r'
    jne .j_dec_t
    mov al,13
    jmp .j_dec_byte
.j_dec_t:
    cmp al,'t'
    jne .j_dec_byte /* escape simples validado */
    mov al,9
.j_dec_byte:
    call .j_byte
    jc .j_dec_bad
    jmp .j_dec_loop
.j_dec_unicode:
    call .j_unicode4
    jc .j_dec_bad
    cmp edx,0xd800
    jb .j_dec_utf
    cmp edx,0xdbff
    ja .j_dec_utf
    sub edx,0xd800
    shl edx,10
    mov ebx,edx
    add esi,2 /* escape Unicode já validado */
    call .j_unicode4
    jc .j_dec_bad
    lea edx,[ebx+edx+0x2400] /* +0x10000-0xdc00 */
.j_dec_utf:
    cmp edx,128
    jb .j_dec_ultimo
    cmp edx,2048
    jb .j_dec_dois
    cmp edx,65536
    jb .j_dec_tres
    mov eax,edx
    shr eax,18
    or al,0xf0
    call .j_byte
    jc .j_dec_bad
    mov eax,edx
    shr eax,12
    and al,63
    or al,0x80
    call .j_byte
    jc .j_dec_bad
    jmp .j_dec_cont6
.j_dec_tres:
    mov eax,edx
    shr eax,12
    or al,0xe0
    call .j_byte
    jc .j_dec_bad
    jmp .j_dec_cont6
.j_dec_dois:
    mov eax,edx
    shr eax,6
    or al,0xc0
    call .j_byte
    jc .j_dec_bad
    jmp .j_dec_ultimo_cont
.j_dec_cont6:
    mov eax,edx
    shr eax,6
    and al,63
    or al,0x80
    call .j_byte
    jc .j_dec_bad
.j_dec_ultimo_cont:
    and dl,63
    or dl,0x80
.j_dec_ultimo:
    mov al,dl
    jmp .j_dec_byte
.j_dec_fim:
    mov byte ptr [edi],0
    clc
    ret
.j_dec_bad:
    stc
    ret
.j_byte:
    cmp edi,[ebp-68]
    jae .j_dec_bad
    test al,al
    jnz .j_byte_ok
    mov dword ptr [ebp-64],1
.j_byte_ok:
    stosb
    clc
    ret
/* Consome espaço JSON, preserva ECX e EAX. */
.j_branco:
    cmp esi,[ebp-4]
    jae .j_wsret
    mov dl,[esi]
    cmp dl,32
    je .j_wsp
    cmp dl,9
    je .j_wsp
    cmp dl,10
    je .j_wsp
    cmp dl,13
    jne .j_wsret
.j_wsp:
    inc esi
    jmp .j_branco
.j_wsret:
    ret
/* EAX profundidade; saída EAX tipo0/1/2, ECX quantidade, CF erro. */
.j_valor:
    push ebx
    push edi
    mov ebx,eax
    cmp ebx,16
    ja .j_vbad
    call .j_branco
    cmp esi,[ebp-4]
    jae .j_vbad
    mov al,[esi]
    cmp al,34
    je .j_string
    cmp al,123
    je .j_objeto
    cmp al,91
    je .j_vetor
    cmp al,'t'
    je .j_true
    cmp al,'f'
    je .j_false
    cmp al,'n'
    je .j_null
    call .j_numero
    jc .j_vbad
    jmp .j_escalar
.j_string:
    call .j_cadeia
    jc .j_vbad
    jmp .j_escalar
.j_true:
    mov eax,0x65757274
    jmp .j_word4
.j_null:
    mov eax,0x6c6c756e
.j_word4:
    lea edx,[esi+4]
    cmp edx,[ebp-4]
    ja .j_vbad
    cmp [esi],eax
    jne .j_vbad
    add esi,4
    jmp .j_escalar
.j_false:
    lea edx,[esi+5]
    cmp edx,[ebp-4]
    ja .j_vbad
    cmp dword ptr [esi],0x736c6166
    jne .j_vbad
    cmp byte ptr [esi+4],'e'
    jne .j_vbad
    add esi,5
.j_escalar:
    xor eax,eax
    xor ecx,ecx
    jmp .j_vok
.j_objeto:
    push 1
    push 125
    jmp .j_cont
.j_vetor:
    push 2
    push 93
.j_cont:
    inc esi
    xor edi,edi
    call .j_branco
    cmp esi,[ebp-4]
    jae .j_cbad
    movzx eax,byte ptr [esi]
    cmp eax,[esp]
    je .j_cfim
.j_item:
    cmp dword ptr [esp+4],1
    jne .j_sub
    call .j_cadeia
    jc .j_cbad
    call .j_branco
    cmp esi,[ebp-4]
    jae .j_cbad
    cmp byte ptr [esi],58
    jne .j_cbad
    inc esi
.j_sub:
    lea eax,[ebx+1]
    call .j_valor
    jc .j_cbad
    inc edi
    call .j_branco
    cmp esi,[ebp-4]
    jae .j_cbad
    movzx eax,byte ptr [esi]
    cmp eax,[esp]
    je .j_cfim
    cmp al,44
    jne .j_cbad
    inc esi
    call .j_branco
    jmp .j_item
.j_cfim:
    inc esi
    add esp,4
    pop eax
    mov ecx,edi
.j_vok:
    pop edi
    pop ebx
    clc
    ret
.j_cbad:
    add esp,8
.j_vbad:
    pop edi
    pop ebx
    stc
    ret
/* O documento inteiro já foi validado UTF-8. Valida escapes, pares
 * surrogate e controles literais. NUL escapado é válido no documento. */
.j_cadeia:
    cmp esi,[ebp-4]
    jae .j_sbad
    cmp byte ptr [esi],34
    jne .j_sbad
    inc esi
.j_sloop:
    cmp esi,[ebp-4]
    jae .j_sbad
    lodsb
    cmp al,34
    je .j_sok
    cmp al,32
    jb .j_sbad
    cmp al,92
    jne .j_sloop
    cmp esi,[ebp-4]
    jae .j_sbad
    lodsb
    cmp al,34
    je .j_sloop
    cmp al,92
    je .j_sloop
    cmp al,47
    je .j_sloop
    cmp al,'b'
    je .j_sloop
    cmp al,'f'
    je .j_sloop
    cmp al,'n'
    je .j_sloop
    cmp al,'r'
    je .j_sloop
    cmp al,'t'
    je .j_sloop
    cmp al,'u'
    jne .j_sbad
    call .j_unicode4
    jc .j_sbad
    cmp edx,0xd800
    jb .j_sloop
    cmp edx,0xdfff
    ja .j_sloop
    cmp edx,0xdbff
    ja .j_sbad
    lea eax,[esi+2]
    cmp eax,[ebp-4]
    ja .j_sbad
    cmp word ptr [esi],0x755c
    jne .j_sbad
    add esi,2
    call .j_unicode4
    jc .j_sbad
    cmp edx,0xdc00
    jb .j_sbad
    cmp edx,0xdfff
    ja .j_sbad
    jmp .j_sloop
.j_sok:
    clc
    ret
.j_sbad:
    stc
    ret
.j_unicode4:
    lea eax,[esi+4]
    cmp eax,[ebp-4]
    ja .j_sbad
    mov ecx,4
    xor edx,edx
.j_hex:
    movzx eax,byte ptr [esi]
    inc esi
    sub eax,'0'
    cmp eax,9
    jbe .j_hexok
    add eax,'0'
    or eax,32
    sub eax,'a'
    cmp eax,5
    ja .j_sbad
    add eax,10
.j_hexok:
    shl edx,4
    or edx,eax
    loop .j_hex
    clc
    ret
.j_numero:
    cmp byte ptr [esi],45
    jne .j_numint
    inc esi
.j_numint:
    cmp esi,[ebp-4]
    jae .j_sbad
    mov al,[esi]
    cmp al,'0'
    jne .j_nonzero
    inc esi
    jmp .j_fracao
.j_nonzero:
    cmp al,'1'
    jb .j_sbad
    cmp al,'9'
    ja .j_sbad
    call .j_digits
.j_fracao:
    cmp esi,[ebp-4]
    jae .j_sok
    cmp byte ptr [esi],46
    jne .j_exp
    inc esi
    call .j_digits
    test ecx,ecx
    jz .j_sbad
.j_exp:
    cmp esi,[ebp-4]
    jae .j_sok
    mov al,[esi]
    cmp al,'e'
    je .j_expd
    cmp al,'E'
    jne .j_sok
.j_expd:
    inc esi
    cmp esi,[ebp-4]
    jae .j_sbad
    mov al,[esi]
    cmp al,43
    je .j_exps
    cmp al,45
    jne .j_expn
.j_exps:
    inc esi
.j_expn:
    call .j_digits
    test ecx,ecx
    jz .j_sbad
    clc
    ret
.j_digits:
    xor ecx,ecx
.j_dloop:
    cmp esi,[ebp-4]
    jae .j_dret
    mov al,[esi]
    cmp al,'0'
    jb .j_dret
    cmp al,'9'
    ja .j_dret
    inc esi
    inc ecx
    jmp .j_dloop
.j_dret:
    ret
p_modelo_json_fim:
/* Gráficos P: cdecl op, operandos reversos da pilha, base,n,resolver.
 * Valida inteiros antes de empacotar 16 bits e cor RGB 24 bits.
 * Usa exclusivamente superfície privada do BRX via syscalls7..11/77..89.
 * Para argumentos geométricos inválidos, envia posição impossível ao
 * kernel para preservar -13 se não há superfície, -22 se há.
 * EAX devolve resultado real (inclusive -errno); INT_MIN = erro P. */
.globl p_modelo_graf_inicio,p_modelo_graf_fim
p_modelo_graf_inicio:
    push ebp
    mov ebp,esp
    sub esp,40
    mov esi,[ebp+12]
    cmp dword ptr [ebp+8],0
    je .gr_rgb
    cmp dword ptr [ebp+8],1
    je .gr_limpar
    cmp dword ptr [ebp+8],5
    je .gr_texto
    mov edx,[esi]
    cmp edx,0xffffff
    ja .gr_invalido
    cmp dword ptr [ebp+8],4
    je .gr_circulo
    mov ebx,[esi+16]
    mov eax,[esi+12]
    cmp ebx,320
    jae .gr_invalido
    cmp eax,200
    jae .gr_invalido
    shl eax,16
    or ebx,eax
    mov ecx,[esi+8]
    mov eax,[esi+4]
    cmp dword ptr [ebp+8],3
    je .gr_linha
    test ecx,ecx
    jle .gr_invalido
    test eax,eax
    jle .gr_invalido
    cmp ecx,320
    jbe .gr_alt
    mov ecx,320
.gr_alt:
    cmp eax,200
    jbe .gr_dim
    mov eax,200
.gr_dim:
    shl eax,16
    or ecx,eax
    mov eax,8
    jmp .gr_sys
.gr_linha:
    cmp ecx,320
    jae .gr_invalido
    cmp eax,200
    jae .gr_invalido
    shl eax,16
    or ecx,eax
    mov eax,79
    jmp .gr_sys
.gr_circulo:
    mov ebx,[esi+12]
    mov eax,[esi+8]
    mov ecx,[esi+4]
    cmp ebx,320
    jae .gr_invalido
    cmp eax,200
    jae .gr_invalido
    cmp ecx,320
    ja .gr_invalido
    shl eax,16
    or ebx,eax
    mov eax,80
    jmp .gr_sys
.gr_limpar:
    mov edx,[esi]
    cmp edx,0xffffff
    ja .gr_invalido
    xor ebx,ebx
    mov ecx,0x00c80140
    mov eax,8
    jmp .gr_sys
.gr_texto:
    mov ebx,[esi+12]
    mov eax,[esi+8]
    mov edx,[esi+4]
    mov dword ptr [ebp-16],0xffffffff
    mov dword ptr [ebp-12],0
    mov dword ptr [ebp-8],0
    mov dword ptr [ebp-4],0
    cmp ebx,320
    jae .gr_texto_sys
    cmp eax,200
    jae .gr_texto_sys
    cmp edx,0xffffff
    ja .gr_texto_sys
    shl eax,16
    or ebx,eax
    mov [ebp-16],ebx
    mov [ebp-12],edx
    mov eax,[esi]
    mov edx,[ebp+16]
    mov ecx,[ebp+20]
    call dword ptr [ebp+24]
    jc .gr_erro
    cmp ecx,64
    ja .gr_texto_sys
    test ecx,ecx
    jnz .gr_texto_req
    inc ecx /* terminador NUL válido; texto vazio não desenha */
.gr_texto_req:
    mov [ebp-8],esi
    mov [ebp-4],ecx
.gr_texto_sys:
    lea ebx,[ebp-16]
    mov eax,11
    jmp .gr_sys
.gr_rgb:
    mov eax,[esi+8]
    mov ebx,[esi+4]
    mov ecx,[esi]
    cmp eax,255
    ja .gr_erro
    cmp ebx,255
    ja .gr_erro
    cmp ecx,255
    ja .gr_erro
    shl eax,16
    shl ebx,8
    or eax,ebx
    or eax,ecx
    jmp .gr_fim
.gr_invalido:
    mov eax,8
    mov ebx,0xffffffff
    xor ecx,ecx
    xor edx,edx
.gr_sys:
    int 0x80
    jmp .gr_fim
.gr_erro:
    mov eax,0x80000000
.gr_fim:
    mov esp,ebp
    pop ebp
    ret
p_modelo_graf_fim:
/* Entrada P: cdecl tipo,dest,alocar,real_ler,retry,bytes.
 * Syscalls73/74/75 console privado; espera cooperativa syscall12.
 * Buffer 256 bytes; destino célula de pilha validada; EBP-44/-40 GC.
 * Valor inválido nunca grava destino, reabre console. Esc sai130. */
.globl p_modelo_console_inicio,p_modelo_console_fim
p_modelo_console_inicio:
    push ebp
    mov ebp,esp
    sub esp,320
    mov edi,[ebp+12]
    cmp edi,0x40003000
    jb .co_erro
    cmp edi,0x40003ffc
    ja .co_erro
    test edi,3
    jnz .co_erro
.co_abrir:
    mov eax,73
    int 0x80
    cmp eax,-16
    jne .co_abriu
    call .co_dormir
    jmp .co_abrir
.co_abriu:
    test eax,eax
    js .co_erro
.co_ler:
    lea ebx,[ebp-320]
    mov ecx,256
    mov eax,74
    int 0x80
    cmp eax,-11
    jne .co_recebeu
    call .co_dormir
    jmp .co_ler
.co_recebeu:
    cmp eax,-125
    je .co_cancelar
    cmp eax,255
    ja .co_abortar
    mov [ebp-8],eax
    cmp dword ptr [ebp+8],1
    je .co_texto
    cmp dword ptr [ebp+8],3
    je .co_real
    lea esi,[ebp-320]
    call .co_brancos
    cmp dword ptr [ebp+8],2
    je .co_logico
    xor ebx,ebx
    mov dl,[esi]
    cmp dl,'-'
    jne .co_mais
    mov ebx,1
    inc esi
    jmp .co_digitos
.co_mais:
    cmp dl,'+'
    jne .co_digitos
    inc esi
.co_digitos:
    xor eax,eax
    xor ecx,ecx
.co_int_loop:
    movzx edx,byte ptr [esi]
    sub edx,'0'
    cmp edx,9
    ja .co_int_fim
    cmp eax,214748364
    ja .co_retry
    jb .co_int_acum
    lea edi,[ebx+7]
    cmp edx,edi
    ja .co_retry
.co_int_acum:
    imul eax,eax,10
    add eax,edx
    inc esi
    inc ecx
    jmp .co_int_loop
.co_int_fim:
    test ecx,ecx
    jz .co_retry
    call .co_brancos
    cmp byte ptr [esi],0
    jne .co_retry
    test ebx,ebx
    jz .co_grava
    neg eax
    jmp .co_grava
.co_logico:
    lea edi,[ebp-320]
    add edi,[ebp-8]
.co_trim:
    cmp edi,esi
    jbe .co_retry
    mov al,[edi-1]
    cmp al,32
    je .co_trim_p
    cmp al,9
    jne .co_log_cmp
.co_trim_p:
    dec edi
    jmp .co_trim
.co_log_cmp:
    mov ecx,edi
    sub ecx,esi
    cmp ecx,1
    jne .co_log_palavra
    cmp byte ptr [esi],'0'
    je .co_falso
    cmp byte ptr [esi],'1'
    je .co_verdade
    jmp .co_retry
.co_log_palavra:
    cmp ecx,5
    jne .co_log_v
    mov eax,[esi]
    or eax,0x20202020
    cmp eax,0x736c6166
    jne .co_retry
    mov al,[esi+4]
    or al,32
    cmp al,'o'
    jne .co_retry
.co_falso:
    xor eax,eax
    jmp .co_grava
.co_log_v:
    cmp ecx,10
    jne .co_retry
    mov eax,[esi]
    or eax,0x20202020
    cmp eax,0x64726576
    jne .co_retry
    mov eax,[esi+4]
    or eax,0x20202020
    cmp eax,0x69656461
    jne .co_retry
    mov ax,[esi+8]
    or ax,0x2020
    cmp ax,0x6f72
    jne .co_retry
.co_verdade:
    mov eax,1
    jmp .co_grava
.co_real:
    lea eax,[ebp-4]
    push eax
    lea eax,[ebp-320]
    push eax
    call dword ptr [ebp+20]
    add esp,8
    test eax,eax
    jz .co_retry
    mov eax,[ebp-4]
    jmp .co_grava
.co_texto:
    call dword ptr [ebp+16]
    jc .co_arena
    lea esi,[ebp-320]
    mov ecx,[ebp-8]
    cld
    rep movsb
    mov byte ptr [edi],0
.co_grava:
    mov edi,[ebp+12]
    mov [edi],eax
    xor eax,eax
    jmp .co_fim
.co_brancos:
    cmp byte ptr [esi],32
    je .co_avanca
    cmp byte ptr [esi],9
    jne .co_bret
.co_avanca:
    inc esi
    jmp .co_brancos
.co_bret:
    ret
.co_retry:
    mov ebx,[ebp+24]
    mov ecx,[ebp+28]
    mov eax,1
    int 0x80
    cmp eax,ecx
    jne .co_erro
    jmp .co_abrir
.co_dormir:
    mov ebx,5
    mov eax,12
    int 0x80
    ret
.co_cancelar:
    mov ebx,130
    xor eax,eax
    int 0x80
    ud2
.co_abortar:
    mov eax,75
    int 0x80
.co_erro:
    mov eax,-1
    jmp .co_fim
.co_arena:
    mov eax,-2
.co_fim:
    mov esp,ebp
    pop ebp
    ret
p_modelo_console_fim:
/* GET P cooperativo: cdecl trecho,handle,base,n,resolver,alocar.
 * Syscalls90/91/92, política compartilhada do gateway Furya.
 * Slot privado512 reservado antes de abrir; falha de rede produz vazio
 * como VM, diagnóstico pelo kernel; espera por ticks, sem busy-loop.
 * Identidade BRX distinta de VM; cancelamento no encerramento nativo. */
.globl p_modelo_http_inicio,p_modelo_http_fim
p_modelo_http_inicio:
    push ebp
    mov ebp,esp
    sub esp,80
    mov eax,[ebp+12]
    mov edx,[ebp+16]
    mov ecx,[ebp+20]
    call dword ptr [ebp+24]
    jc .ht_erro
    mov [ebp-4],esi
    mov [ebp-8],ecx
    call dword ptr [ebp+28]
    jc .ht_arena
    mov [ebp-12],eax
    mov [ebp-16],edi
    mov ebx,[ebp-4]
    mov ecx,[ebp-8]
    mov eax,90
    int 0x80
    test eax,eax
    js .ht_vazio
.ht_pedir:
    mov ebx,[ebp-16]
    mov ecx,512
    mov edx,[ebp+8]
    mov eax,91
    int 0x80
    cmp eax,-11
    jne .ht_resposta
    mov ebx,5
    mov eax,12
    int 0x80
    jmp .ht_pedir
.ht_resposta:
    cmp eax,511
    jbe .ht_ok
    mov eax,92
    int 0x80
.ht_vazio:
    mov edi,[ebp-16]
    mov byte ptr [edi],0
.ht_ok:
    mov eax,[ebp-12]
    jmp .ht_fim
.ht_erro:
    mov eax,-1
    jmp .ht_fim
.ht_arena:
    mov eax,-2
.ht_fim:
    mov esp,ebp
    pop ebp
    ret
p_modelo_http_fim:

/* Modelos ALU de pilha i386. Saltos a erros têm campo DWORD de
 * relocação explícito, saltos internos são resolvidos pelo assembler. */
.globl p_modelo_alu_soma_inicio,p_modelo_alu_soma_fim
.globl p_modelo_alu_soma_over
p_modelo_alu_soma_inicio:
    pop ebx
    pop eax
    add eax,ebx
    .byte 0x0f,0x80
p_modelo_alu_soma_over:
    .long 0
    push eax
p_modelo_alu_soma_fim:
.globl p_modelo_alu_sub_inicio,p_modelo_alu_sub_fim
.globl p_modelo_alu_sub_over
p_modelo_alu_sub_inicio:
    pop ebx
    pop eax
    sub eax,ebx
    .byte 0x0f,0x80
p_modelo_alu_sub_over:
    .long 0
    push eax
p_modelo_alu_sub_fim:
.globl p_modelo_alu_mul_inicio,p_modelo_alu_mul_fim
.globl p_modelo_alu_mul_over
p_modelo_alu_mul_inicio:
    pop ebx
    pop eax
    imul eax,ebx
    .byte 0x0f,0x80
p_modelo_alu_mul_over:
    .long 0
    push eax
p_modelo_alu_mul_fim:
.globl p_modelo_alu_div_inicio,p_modelo_alu_div_fim
.globl p_modelo_alu_div_zero
.globl p_modelo_alu_div_over
p_modelo_alu_div_inicio:
    pop ebx
    pop eax
    test ebx,ebx
    .byte 0x0f,0x84
p_modelo_alu_div_zero:
    .long 0
    cmp eax,0x80000000
    jne .alu_div_normal
    cmp ebx,-1
    .byte 0x0f,0x84
p_modelo_alu_div_over:
    .long 0
.alu_div_normal:
    cdq
    idiv ebx
    push eax
p_modelo_alu_div_fim:
.globl p_modelo_alu_resto_inicio,p_modelo_alu_resto_fim
.globl p_modelo_alu_resto_zero
p_modelo_alu_resto_inicio:
    pop ebx
    pop eax
    test ebx,ebx
    .byte 0x0f,0x84
p_modelo_alu_resto_zero:
    .long 0
    cmp ebx,-1
    jne .alu_rest_normal
    xor eax,eax
    jmp .alu_rest_fim
.alu_rest_normal:
    cdq
    idiv ebx
    mov eax,edx
.alu_rest_fim:
    push eax
p_modelo_alu_resto_fim:
.globl p_modelo_alu_neg_inicio,p_modelo_alu_neg_fim
.globl p_modelo_alu_neg_over
p_modelo_alu_neg_inicio:
    pop eax
    neg eax
    .byte 0x0f,0x80
p_modelo_alu_neg_over:
    .long 0
    push eax
p_modelo_alu_neg_fim:
.globl p_modelo_alu_abs_inicio,p_modelo_alu_abs_fim
.globl p_modelo_alu_abs_over
p_modelo_alu_abs_inicio:
    pop eax
    test eax,eax
    jns .alu_abs_fim
    neg eax
    .byte 0x0f,0x80
p_modelo_alu_abs_over:
    .long 0
.alu_abs_fim:
    push eax
p_modelo_alu_abs_fim:
.globl p_modelo_alu_nao_inicio,p_modelo_alu_nao_fim
p_modelo_alu_nao_inicio:
    pop eax
    test eax,eax
    sete al
    movzx eax,al
    push eax
p_modelo_alu_nao_fim:
.globl p_modelo_alu_bool_inicio,p_modelo_alu_bool_fim
p_modelo_alu_bool_inicio:
    pop eax
    test eax,eax
    setne al
    movzx eax,al
    push eax
p_modelo_alu_bool_fim:
.globl p_modelo_alu_igual_inicio,p_modelo_alu_igual_fim
p_modelo_alu_igual_inicio:
    pop ebx
    pop eax
    cmp eax,ebx
    sete al
    movzx eax,al
    push eax
p_modelo_alu_igual_fim:
.globl p_modelo_alu_dif_inicio,p_modelo_alu_dif_fim
p_modelo_alu_dif_inicio:
    pop ebx
    pop eax
    cmp eax,ebx
    setne al
    movzx eax,al
    push eax
p_modelo_alu_dif_fim:
.globl p_modelo_alu_menor_inicio,p_modelo_alu_menor_fim
p_modelo_alu_menor_inicio:
    pop ebx
    pop eax
    cmp eax,ebx
    setl al
    movzx eax,al
    push eax
p_modelo_alu_menor_fim:
.globl p_modelo_alu_maior_inicio,p_modelo_alu_maior_fim
p_modelo_alu_maior_inicio:
    pop ebx
    pop eax
    cmp eax,ebx
    setg al
    movzx eax,al
    push eax
p_modelo_alu_maior_fim:
.globl p_modelo_alu_menorig_inicio,p_modelo_alu_menorig_fim
p_modelo_alu_menorig_inicio:
    pop ebx
    pop eax
    cmp eax,ebx
    setle al
    movzx eax,al
    push eax
p_modelo_alu_menorig_fim:
.globl p_modelo_alu_maiorig_inicio,p_modelo_alu_maiorig_fim
p_modelo_alu_maiorig_inicio:
    pop ebx
    pop eax
    cmp eax,ebx
    setge al
    movzx eax,al
    push eax
p_modelo_alu_maiorig_fim:
.section .note.GNU-stack,"",@progbits
