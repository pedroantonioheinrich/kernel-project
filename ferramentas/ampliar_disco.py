#!/usr/bin/env python3
"""Amplia uma imagem BRFS reconhecida, preservando o prefixo e criando backup exclusivo."""
import fcntl,hashlib,os,pathlib,sys
p=pathlib.Path(sys.argv[1])
if p.is_symlink() or not p.is_file():sys.exit("Imagem dedicada regular obrigatória; feche o QEMU.")
with p.open("r+b") as f:
    try:fcntl.lockf(f,fcntl.LOCK_EX|fcntl.LOCK_NB)
    except OSError:sys.exit("Imagem em uso; feche todas as instâncias do QEMU.")
    tamanho=os.fstat(f.fileno()).st_size
    assinatura=f.read(6)
    if assinatura!=b"BRFS1\0" or tamanho not in (1048576,16777216):sys.exit("Imagem inválida; não alterada.")
    if tamanho==16777216:sys.exit("Imagem já ampliada. Inicie o kernel e use MIGRAR3.")
    f.seek(0);original=f.read()
    backup=p.with_name(p.name+".brfs2-backup")
    try:
        with backup.open("xb") as b:
            b.write(original);b.flush();os.fsync(b.fileno())
    except FileExistsError:
        if backup.is_symlink() or not backup.is_file() or backup.read_bytes()!=original:
            sys.exit("Backup existente não corresponde à imagem; nenhuma alteração feita.")
    if backup.read_bytes()!=original:sys.exit("Backup não verificado; imagem não alterada.")
    f.truncate(16777216);f.flush();os.fsync(f.fileno());f.seek(0)
    if f.read(tamanho)!=original:sys.exit("Falha de verificação; preserve o backup.")
    print("Imagem ampliada para 16 MiB; prefixo de 1 MiB preservado.")
    print("Backup:",backup)
    print("SHA256 original:",hashlib.sha256(original).hexdigest())
    print("Agora inicie o kernel, consulte VOLUME e execute MIGRAR3.")
