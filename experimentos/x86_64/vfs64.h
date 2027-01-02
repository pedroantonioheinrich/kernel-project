#ifndef FURYA_VFS64_H
#define FURYA_VFS64_H
#include "brfs64.h"
#include "vfs_temporarios64.h"
typedef __UINT64_TYPE__ vfs_u64;
typedef __INT64_TYPE__ vfs_i64;
#define VFS_ROOT 16
#define VFS_REG 1
#define VFS_DIR 4
#define VFS_MODULO 1
#define VFS_BRFS 2
#define VFS_BRFS_RAIZ 31
#define VFS_BRFS_INICIO 32
#define VFS_RESOLVER 0
#define VFS_LISTAR 1
#define VFS_TIPO 2
#define VFS_TMP_OPEN 3
#define VFS_TMP_UNLINK 4
#define VFS_TMP_RENAME 5
#define VFS_TMP_FTRUNCATE 6
#define VFS_TMP_TRUNCATE 7
#define VFS_CWD_PATH 8
#define VFS_STATFS 9
#define VFS_MAGIC_RAIZ 0x46555259U
#define VFS_MAGIC_TMP 0x4652544dU
#define VFS_MAGIC_BRFS 0x42524633U
struct vfs_rename_req {vfs_u64 base,n,flags; const char *caminho;};
_Static_assert(sizeof(struct vfs_rename_req)==32,"ABI rename");
struct vfs_registro {
    vfs_u64 inode, proximo;
    unsigned char tipo, tamanho;
    char nome[64];
};
_Static_assert(sizeof(struct vfs_registro)==88,"ABI VFS");
/* Layout statfs Linux x86-64, sem inventar capacidade de disco host. */
struct vfs_statfs {
    vfs_u64 tipo,bloco,blocos,livres,disponiveis,arquivos,arquivos_livres,fsid;
    vfs_u64 nome_max,fragmento,flags,reservado[4];
};
_Static_assert(sizeof(struct vfs_statfs)==120&&__builtin_offsetof(struct vfs_statfs,flags)==80,"ABI statfs");
vfs_i64 vfs64(unsigned op,vfs_u64 id,const char *caminho,vfs_u64 n,
              vfs_u64 recursos,struct vfs_registro *saida,const struct brfs64_plano *volume,
              struct tmp64_estado *temporarios);
#endif
