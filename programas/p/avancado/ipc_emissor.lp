inicio() {
    se(ipc_publicar("p_elf_emissor") != 0) { retorne 1; }
    inteiro pid = ipc_localizar("p_elf_receptor");
    se(pid <= 0) { retorne 2; }
    se(ipc_enviar_hex(pid,"xyz") != -22) { retorne 3; }
    se(ipc_enviar(pid,"ação") != 6) { retorne 4; }
    cadeia receber = ipc_receber_hex();
    inteiro tent = 0;
    enquanto(ipc_status() == -11 && tent < 600) {
        esperar(30);
        receber = ipc_receber_hex();
        tent++;
    }
    se(!iguais(receber,"4f4b002a") || ipc_origem() != pid || ipc_status() != 4) { retorne 5; }
    exibir("P ELF IPC: resposta binaria confirmada.");
    ipc_fechar();
    retorne 0;
}
