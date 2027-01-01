funcao inteiro responder(inteiro pid) efeitos ipc {
    retorne ipc_enviar_hex(pid,"4f4b002a");
}
blood test ipc_isolado {
    afirmar(ipc_publicar("nao_real") == -13,"Sem abrir canal real");
    afirmar(ipc_enviar(100,"segredo") == -13,"Sem enviar");
    afirmar(iguais(ipc_receber(),""),"Sem receber");
    afirmar(ipc_status() == -13 && ipc_origem() == 0,"Status controlado");
}
inicio() {
    se(ipc_status() != 0) { retorne 1; }
    se(ipc_publicar("p_elf_receptor") != 0) { retorne 2; }
    exibir("P ELF IPC: receptor pronto.");
    cadeia msg = ipc_receber();
    inteiro tent = 0;
    enquanto(ipc_status() == -11 && tent < 600) {
        esperar(30);
        msg = ipc_receber();
        tent++;
    }
    se(!iguais(msg,"ação") || ipc_status() != 6 || ipc_origem() <= 0) { retorne 3; }
    inteiro pid = ipc_origem();
    se(responder(pid) != 4) { retorne 4; }
    se(ipc_fechar() != 0) { retorne 5; }
    exibir("P ELF IPC: receptor respondeu.");
    retorne 0;
}
