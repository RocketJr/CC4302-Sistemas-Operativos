/* Leonardo Rikhardsson */
/* Implemente aqui el driver para /dev/prodcons */
/* Necessary includes for device drivers */
#include <linux/init.h>
/* #include <linux/config.h> */
#include <linux/module.h> /* Siempre va */
#include <linux/kernel.h> /* printk() */ /* Siempre va */
#include <linux/slab.h> /* kmalloc() */
#include <linux/fs.h> /* everything... */
#include <linux/errno.h> /* error codes */
#include <linux/types.h> /* size_t */
#include <linux/proc_fs.h>
#include <linux/fcntl.h> /* O_ACCMODE */
#include <linux/uaccess.h> /* copy_from/to_user */

#include "kmutex.h"

MODULE_LICENSE("Dual BSD/GPL"); /* Siempre va */

/* Declaration of prodcons.c functions */
static int prodcons_open(struct inode *inode, struct file *filp);    // inicializar el dispositivo
static int prodcons_release(struct inode *inode, struct file *filp); // finalizar el dispositivo
static ssize_t prodcons_read(struct file *filp, char *buf, size_t count, loff_t *f_pos); // que hacer en lectura
static ssize_t prodcons_write(struct file *filp, const char *buf, size_t count, loff_t *f_pos); // que hacer en escritura

void prodcons_exit(void);
int prodcons_init(void);

/* Structure that declares the usual file */
/* access functions */
struct file_operations prodcons_fops = {
  read: prodcons_read,
  write: prodcons_write,
  open: prodcons_open,
  release: prodcons_release
};

/* Declaration of the init and exit functions */
module_init(prodcons_init);
module_exit(prodcons_exit);

/* -------- El driver para lecturas sincronas -------- */

#define TRUE 1
#define FALSE 0

/* Global variables of the driver */

int prodcons_major = 61;     /* Major number */

/* Buffer to store data */
#define MAX_SIZE 8192

static char *prodcons_buffer;  // contenido
static int size;      // cuando espacio del buffer esta ocupado
static int has_data = 0;

/* El mutex y la condicion para prodcons */
static KMutex mutex;
static KCondition cond;       // util para despertar a lectores y escritores pendientes

int prodcons_init(void) {
  int rc;
  
  /* Registering device */ 
  // registrar dispositivo con el numero major como "prodcons" el cual corre las funciones en "prodcons_ops"
  rc = register_chrdev(prodcons_major, "prodcons", &prodcons_fops);
  if (rc < 0) {
    printk(
      "<1>prodcons: cannot obtain major number %d\n", prodcons_major);
    return rc;
  }
  
  size= 0;
  m_init(&mutex);
  c_init(&cond);
  
  /* Allocating prodcons_buffer */
  prodcons_buffer = kmalloc(MAX_SIZE, GFP_KERNEL);
  if (prodcons_buffer==NULL) {
    prodcons_exit();
    return -ENOMEM;
  }
  memset(prodcons_buffer, 0, MAX_SIZE);
  
  printk("<1>Inserting prodcons module\n");
  return 0;
}
  
void prodcons_exit(void) {
  /* Freeing the major number */
  unregister_chrdev(prodcons_major, "prodcons");

  /* Freeing buffer prodcons */
  if (prodcons_buffer) {
    kfree(prodcons_buffer);
  }

  printk("<1>Removing prodcons module\n");
}

static int prodcons_open(struct inode *inode, struct file *filp) {
  char *mode=   filp->f_mode & FMODE_WRITE ? "write" :
                filp->f_mode & FMODE_READ ? "read" :
                "unknown";
  printk("<1>open %p for %s\n", filp, mode);
  return 0;
}

static int prodcons_release(struct inode *inode, struct file *filp) {
  printk("<1>release %p\n", filp);
  return 0;
}

static ssize_t prodcons_read(struct file *filp, char *buf,
                    size_t ucount, loff_t *f_pos) {
  ssize_t rc;
  int count= ucount;
  
  printk("<1>read %p %d\n", filp, count);
  m_lock(&mutex);
  
  while (!has_data) {
    /* si no hay nada en el buffer, el lector espera */
    if (c_wait(&cond, &mutex)) {
      printk("<1>read interrupted\n");
      rc= -EINTR;
      goto epilog;
    }
  }
  
  if (count > size) {
    count= size;
  }
  
  if (copy_to_user(buf, prodcons_buffer, count) != 0) {
    rc= -EFAULT;
    goto epilog;
  }
  
  has_data=0;
  size= 0;
  rc= count;
  
epilog:
  c_broadcast(&cond);
  m_unlock(&mutex);
  return rc;
}

static ssize_t prodcons_write( struct file *filp, const char *buf,
                      size_t ucount, loff_t *f_pos) {
  ssize_t rc;
  int count= ucount;
  
  printk("<1>write %p %d\n", filp, count);
  m_lock(&mutex);
  
  while (has_data) {
    /* si el buffer esta lleno, el escritor espera */
    if (c_wait(&cond, &mutex)) {
      printk("<1>write interrupted\n");
      rc= -EINTR;
      goto epilog;
    }
  }
  
  if (copy_from_user(prodcons_buffer, buf, count) != 0) {
    rc = -EFAULT;
    goto epilog;
  }
  
  size= count;
  has_data= 1;
  rc= count;
  
  c_broadcast(&cond);
  
epilog:
  m_unlock(&mutex);
  return rc;
}

