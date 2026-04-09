#include <linux/module.h>       /* Needed by all modules */
#include <linux/kernel.h>       /* Needed for KERN_INFO  */
#include <linux/init.h>         /* Needed for the macros */
#include <linux/fs.h>           /* libfs stuff           */
#include <linux/buffer_head.h>  /* buffer_head           */
#include <linux/slab.h>         /* kmem_cache            */
#include "assoofs.h"

MODULE_LICENSE("GPL");

/*
 *  Prototipos de funciones
 */
static struct dentry *assoofs_mount(struct file_system_type *fs_type, int flags, const char *dev_name, void *data);
int assoofs_fill_super(struct super_block *sb, void *data, int silent);
struct assoofs_inode_info *assoofs_get_inode_info(struct super_block *sb, uint64_t inode_no);
ssize_t assoofs_read(struct file * filp, char __user * buf, size_t len, loff_t * ppos);
ssize_t assoofs_write(struct file * filp, const char __user * buf, size_t len, loff_t * ppos);
static int assoofs_iterate(struct file *filp, struct dir_context *ctx);
static int assoofs_create(struct mnt_idmap *idmap, struct inode *dir, struct dentry *dentry, umode_t mode, bool excl);
struct dentry *assoofs_lookup(struct inode *parent_inode, struct dentry *child_dentry, unsigned int flags);
static struct inode *assoofs_get_inode(struct super_block *sb, int ino) ;
struct dentry *assoofs_mkdir(struct mnt_idmap *idmap, struct inode *dir , struct dentry *dentry, umode_t mode);
static int assoofs_remove(struct inode *dir, struct dentry *dentry);

/*
 *  Estructuras de datos necesarias
 */

// Definicion del tipo de sistema de archivos assoofs
static struct file_system_type assoofs_type = {
    .owner   = THIS_MODULE,
    .name    = "assoofs",
    .mount   = assoofs_mount,
    .kill_sb = kill_block_super,
};

// Operaciones sobre ficheros
const struct file_operations assoofs_file_operations = {
    .read = assoofs_read,
    .write = assoofs_write,
};

// Operaciones sobre dircctorios
const struct file_operations assoofs_dir_operations = {
    .owner = THIS_MODULE,
    .iterate_shared = assoofs_iterate,
};
// Operaciones sobre inodos
static struct inode_operations assoofs_inode_ops = {
    .create = assoofs_create,
    .lookup = assoofs_lookup,
    .mkdir = assoofs_mkdir,
    .unlink = assoofs_remove,
    .rmdir = assoofs_remove,
};
// Operaciones sobre el superbloque
static const struct super_operations assoofs_sops = {
    .drop_inode = generic_delete_inode,
};


/*
 *  Funciones que realizan operaciones sobre ficheros
 */

ssize_t assoofs_read(struct file * filp, char __user * buf, size_t len, loff_t * ppos) {
    printk(KERN_INFO "Read request\n");
    return 0;
}

ssize_t assoofs_write(struct file * filp, const char __user * buf, size_t len, loff_t * ppos) {
    printk(KERN_INFO "Write request\n");
    return 0;
}

/*
 *  Funciones que realizan operaciones sobre directorios
 */

static int assoofs_iterate(struct file *filp, struct dir_context *ctx) {
    printk(KERN_INFO "Iterate request\n");
    return 0;
}

/*
 *  Funciones que realizan operaciones sobre inodos
 */
struct dentry *assoofs_lookup(struct inode *parent_inode, struct dentry *child_dentry, unsigned int flags) {
    struct assoofs_inode_info *parent_info = parent_inode->i_private;
    struct super_block *sb = parent_inode->i_sb;
    struct buffer_head *bh;
    struct assoofs_dir_record_entry *record;
    int i;

    printk(KERN_INFO "Lookup request\n");

    // 1. Acceder al bloque de disco con el contenido del directorio padre
    bh = sb_bread(sb, parent_info->data_block_number);
    record = (struct assoofs_dir_record_entry *)bh->b_data;

    // 2. Recorrer el contenido del directorio buscando la entrada
    for (i=0; i < parent_info->dir_children_count; i++) {
        if (!strcmp(record->filename, child_dentry->d_name.name) && record->entry_removed == ASSOOFS_FALSE) {
            struct inode *inode = assoofs_get_inode(sb, record->inode_no); 
            inode_init_owner(&nop_mnt_idmap,inode, parent_inode, ((struct assoofs_inode_info *)inode->i_private)->mode);
            d_add(child_dentry, inode);
            return NULL;
        }
    record++;
    }


    brelse(bh);
    return NULL; 
}
static struct inode *assoofs_get_inode(struct super_block *sb, int ino) {
    struct assoofs_inode_info *inode_info;
    struct inode *inode;

    // 1. Obtener la información persistente del inodo
    inode_info = assoofs_get_inode_info(sb, ino);
    if (!inode_info) {
        return (struct inode *)-1; // Retorno de error -1 como pediste
    }

    // 2. Crear el inodo en memoria
    inode = new_inode(sb);
    if (!inode) {
        return (struct inode *)-1; // Retorno de error -1
    }

    // 3. Asignar los campos básicos
    inode->i_ino = ino;
    inode->i_sb = sb;
    inode->i_op = &assoofs_inode_ops;

    // 4. Asignar operaciones dependiendo de si es fichero o directorio
    if (S_ISDIR(inode_info->mode))
        inode->i_fop = &assoofs_dir_operations;
    else if (S_ISREG(inode_info->mode))
        inode->i_fop = &assoofs_file_operations;
    else {
        printk(KERN_ERR "ASSOOFS: Tipo de inodo desconocido.\n");
        return (struct inode *)-1; // Retorno de error -1
    }

    // 5. Fechas e información privada
    struct timespec64 ts = current_time(inode);
    inode_set_ctime(inode, ts.tv_sec, ts.tv_nsec);
    inode_set_mtime(inode, ts.tv_sec, ts.tv_nsec);
    inode_set_atime(inode, ts.tv_sec, ts.tv_nsec);
    
    inode->i_private = inode_info;

    return inode;
}


static int assoofs_create(struct mnt_idmap *idmap, struct inode *dir, struct dentry *dentry, umode_t mode, bool excl) {
    printk(KERN_INFO "New file request\n");
    return 0;
}

struct dentry *assoofs_mkdir(struct mnt_idmap *idmap, struct inode *dir , struct dentry *dentry, umode_t mode){
    printk(KERN_INFO "New directory request\n");
    return 0;
}

static int assoofs_remove(struct inode *dir, struct dentry *dentry){
    printk(KERN_INFO "assoofs_remove request\n");
    return 0;
}

/*
 *  Inicialización del superbloque
 */

   int assoofs_fill_super(struct super_block *sb, void *data, int silent) {   
    struct buffer_head *bh;
    struct assoofs_super_block_info *assoofs_sb_disco;
    struct inode *root_inode;

    printk(KERN_INFO "assoofs_fill_super request\n");

    // 1.- Leer el bloque 0 [cite: 861, 876]
    bh = sb_bread(sb, ASSOOFS_SUPERBLOCK_BLOCK_NUMBER);
    if (!bh) {
        printk(KERN_ERR "ASSOOFS: No se pudo leer el bloque 0\n");
        return -EIO;
    }

    assoofs_sb_disco = (struct assoofs_super_block_info *)bh->b_data;

    // 2.- Comprobar parámetros (Usando nombres correctos de assoofs.h) [cite: 153, 154, 879]
    if (assoofs_sb_disco->magic != ASSOOFS_MAGIC) {
        printk(KERN_ERR "Invalid magic number\n");
        brelse(bh);
        return -1;
    }
    if (assoofs_sb_disco->block_size != ASSOOFS_DEFAULT_BLOCK_SIZE) {
        printk(KERN_ERR "Invalid block size\n");
        brelse(bh);
        return -1;
    }

    // 3.- Copiar información al superbloque del kernel [cite: 880-888]
    sb->s_magic = ASSOOFS_MAGIC;
    sb->s_maxbytes = ASSOOFS_DEFAULT_BLOCK_SIZE;
    sb->s_op = &assoofs_sops;

    // ¡CRUCIAL!: Reservamos memoria propia para que sobreviva al brelse 
    sb->s_fs_info = kmalloc(sizeof(struct assoofs_super_block_info), GFP_KERNEL);
    memcpy(sb->s_fs_info, assoofs_sb_disco, sizeof(struct assoofs_super_block_info));

    // 4.- Crear inodo raíz
    root_inode = new_inode(sb);
    if (!root_inode) {
        printk(KERN_ERR "ASSOOFS: No se pudo crear el inodo raiz\n");
    } else {
        inode_init_owner(&nop_mnt_idmap, root_inode, NULL, S_IFDIR); 

        root_inode->i_ino = ASSOOFS_ROOTDIR_INODE_NUMBER; 
        root_inode->i_sb = sb;
        root_inode->i_op = &assoofs_inode_ops; 
        root_inode->i_fop = &assoofs_dir_operations; 

        struct timespec64 ts = current_time(root_inode); 
        inode_set_ctime(root_inode, ts.tv_sec, ts.tv_nsec);
        inode_set_mtime(root_inode, ts.tv_sec, ts.tv_nsec);
        inode_set_atime(root_inode, ts.tv_sec, ts.tv_nsec);

        // Ahora assoofs_get_inode_info podrá leer sb->s_fs_info sin fallar
        root_inode->i_private = assoofs_get_inode_info(sb, ASSOOFS_ROOTDIR_INODE_NUMBER); 

        sb->s_root = d_make_root(root_inode); 
        if (!sb->s_root) {
            printk(KERN_ERR "ASSOOFS: Error al asignar la raiz\n");
        }
    }

    brelse(bh); // Liberamos el buffer de disco de forma segura 
    return 0;
}

struct assoofs_inode_info *assoofs_get_inode_info(struct super_block *sb, uint64_t inode_no) {
    struct buffer_head *bh;
    struct assoofs_inode_info *inode_info_disco;
    struct assoofs_super_block_info *afs_sb = sb->s_fs_info;
    struct assoofs_inode_info *buffer_retorno = NULL;
    int i;

    printk(KERN_INFO "assoofs_get_inode_info\n");

    // Leer el almacén de inodos (Bloque 1)
    bh = sb_bread(sb, ASSOOFS_INODESTORE_BLOCK_NUMBER);
    if (!bh) {
        printk(KERN_ERR "ASSOOFS: No se pudo leer el bloque de inodos\n");
        return NULL;
    }

    inode_info_disco = (struct assoofs_inode_info *)bh->b_data;

    // Buscar el inodo concreto
    for (i = 0; i < afs_sb->inodes_count; i++) {
        if (inode_info_disco->inode_no == inode_no) {
            buffer_retorno = kmalloc(sizeof(struct assoofs_inode_info), GFP_KERNEL);
            if (buffer_retorno) {
                memcpy(buffer_retorno, inode_info_disco, sizeof(*buffer_retorno));
            }
            break;
        }
        inode_info_disco++;
    }

    brelse(bh);
    return buffer_retorno;
}

/*
 *  Montaje de dispositivos assoofs
 */
static struct dentry *assoofs_mount(struct file_system_type *fs_type, int flags, const char *dev_name, void *data) {
    struct dentry *ret;
    printk(KERN_INFO "assoofs_mount request\n");
    ret = mount_bdev(fs_type, flags, dev_name, data, assoofs_fill_super);
    // Control de errores a partir del valor de retorno. En este caso se puede utilizar la macro IS_ERR: if (IS_ERR(ret)) ...
    return ret;
}



static int __init assoofs_init(void) {
    int ret;
    printk(KERN_INFO "assoofs_init request\n");
    ret = register_filesystem(&assoofs_type);
    // Control de errores a partir del valor de retorno
    return ret;
}

static void __exit assoofs_exit(void) {
    int ret;
    printk(KERN_INFO "assoofs_exit request\n");
    ret = unregister_filesystem(&assoofs_type);
    // Control de errores a partir del valor de retorno
}

module_init(assoofs_init);
module_exit(assoofs_exit);
