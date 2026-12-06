#ifndef CQEMUKIT_H
#define CQEMUKIT_H

#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif
#ifndef _XOPEN_SOURCE_EXTENDED
#define _XOPEN_SOURCE_EXTENDED 1
#endif
#ifndef NCURSES_WIDECHAR
#define NCURSES_WIDECHAR 1
#endif

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <locale.h>
#include <wchar.h>
#if defined(__has_include)
# if __has_include(<ncursesw/curses.h>)
#  include <ncursesw/curses.h>
# else
#  include <ncurses.h>
# endif
#else
# include <ncurses.h>
#endif
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/utsname.h>
#include <sys/types.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define APP_NAME    "CQemuKit"
#define APP_VERSION "1.86"

#define S_RED (COLOR_PAIR(3) | A_BOLD)

#define APP_AUTHOR  "How"
#define APP_EMAIL   "3693257606@qq.com"

#define PATHBUF 512
#define MAXEXTRA 8
#define MAXARGV 96

#define SOCKPATH_MAX 98

#define EXIT_OK 0
#define EXIT_USER_CANCEL 1
#define EXIT_MISS_DEPEND 2
#define EXIT_FILE_MISS 3
#define EXIT_FILE_CORRUPT 4
#define EXIT_QEMU_FAIL 5
#define EXIT_INVALID_PARAM 6

typedef struct {
    char name[64];
    char arch[16];
    char machine[32];
    char cpu[32];
    int  cores, threads;
    int  mem;
    int  mem_auto;
    char gpu[32];
    char audio[24];
    char if_type[16];
    int  nvirt;
    char firmware[16];
    char bios_file[PATHBUF];
    char code_file[PATHBUF];
    char vars_file[PATHBUF];
    char hda[PATHBUF];
    char hda2[PATHBUF];
    char cdrom[PATHBUF];
    char cdrom2[PATHBUF];
    char fda[PATHBUF];
    char fdb[PATHBUF];
    int  shared;
    char shared_path[PATHBUF];
    int  share_mode;
    int  share_ro;
    int  share_auto;
    char share_tag[64];
    char share_mnt[PATHBUF];
    char nic[40];
    int  net_user;
    int  ssh_port;
    char dns1[32];
    char dns2[32];
    char boot[8];
    int  boot_menu;
    char display[16];
    int  vnc_ext;
    char vnc_addr[32];
    int  vnc_port;
    char vnc_pass[32];
    int  spice_port;
    int  localtime;
    int  overcommit;
    char args[512];
} VM;

typedef struct {
    char name[256];
    int isdir;
    long long size;
} FEnt;

typedef struct {
    char name[64];
    char arch[16];
    char machine[32];
    char cpu[24];
    int  mem;
    int  cores;
    int  running;
    int  st;
    char display[16];
    int  vnc_port;
    int  vnc_ext;
} Card;

enum {
    F_ARCH = 1, F_MACHINE, F_CPU, F_CORES, F_THREADS, F_MEM, F_GPU, F_AUDIO,
    F_HDA, F_HDA2, F_CD, F_CD2, F_FDA, F_FDB, F_IFTYPE, F_SHARED,
    F_SHARE_ON, F_SHARE_TAG, F_SHARE_MNT, F_SHARE_RO, F_SHARE_AUTO,
    F_DISPLAY, F_VNCADDR, F_VNCPORT, F_VNCPASS, F_SPICE,
    F_NIC, F_NETUSER, F_SSH, F_DNS1, F_DNS2, F_BOOT, F_BOOTMENU,
    F_FW, F_BIOS, F_CODE, F_VARS, F_LOCALTIME, F_OVERCOMMIT, F_NVIRT, F_ARGS
};

typedef struct { int hdr; const char *label; int id; } Row;

typedef struct {
    char home[PATHBUF];
    char root[PATHBUF];
    char conf[PATHBUF];
    char firmware[PATHBUF];
    char cache[PATHBUF];
    char run[PATHBUF];
    char legacy[PATHBUF];
    char prefix[PATHBUF];
    int  termux;
} App;

App *app_get(void);
void app_init(const char *home_override);
int  app_migrate(void);
const char *app_legacy_conf(void);
int  app_is_termux(void);

#define HOME_DIR   (app_get()->home)
#define ROOT_DIR   (app_get()->root)
#define CONF_DIR   (app_get()->conf)
#define FW_DIR     (app_get()->firmware)
#define CACHE_DIR  (app_get()->cache)
#define RUN_DIR    (app_get()->run)
#define PREFIX_DIR (app_get()->prefix)

typedef struct {
    const char *arch;
    const char *code;
    const char *vars;
    int  qcow2;
} FwPair;

extern const FwPair FW_PAIRS[];
extern const char *const FW_FILES[];

int  fw_pair_count(void);
const FwPair *fw_pair_at(int i);

int  fw_pick(const char *arch, const char *const *roots, int nroots,
             char *code, int cn, char *vars, int vn, char *why, int wn);

long long fw_size_class(long long size);
int  fw_size_ok(long long size);

int  fw_vars_match(long long code_size, long long vars_size);

int  fw_find(const char *arch, char *code, int cn, char *vars, int vn,
             char *why, int wn);
void fw_path(char *out, int n, const char *name);

int  probe_version(const char *text, int *major, int *minor);
int  probe_machine_has(const char *help_text, const char *machine);
int  probe_qemu_version(const char *qemu, int *major, int *minor);
int  probe_qemu_machine(const char *qemu, const char *machine, char *err, int errn);
int  probe_accel_ok(const char *qemu, char *err, int errn);
void probe_invalidate_cache(void);
int  fw_file_count(void);

enum { OS_UNKNOWN = 0, OS_DEBIAN, OS_FEDORA, OS_ARCH, OS_SUSE };
int  os_release_parse(const char *text);
const char *os_release_name(int family);
const char *os_install_hint(int family, int want_arm);
int  os_release_detect(void);

void trim(char *s);
void cpy_s(char *dst, size_t n, const char *src);
void fmt_to(char *dst, size_t n, const char *fmt, ...);
int file_exists(const char *p);
int dir_exists(const char *p);
void ensure_dir(const char *p);
const char *base_name(const char *p);
void fmt_bytes(char *out, size_t n, long long bytes);
void migrate_configs(void);

typedef struct { char name[64]; char dir[PATHBUF]; } RDir;
extern VM vm;
extern RDir g_rdir[64];
extern int g_rdir_n;
extern char g_port_note[128];
extern char g_cpu_note[128];

void vm_defaults(VM *v);
void run_dir_of_disk(const char *disk, const char *name, char *out, int n);
void runtime_dir_for(const char *name, char *out, int n);
void conf_path(const char *name, char *out, int n);
void conf_path_legacy(const char *name, char *out, int n);
int conf_resolve(const char *name, char *out, int n);
void copyfield(char *dst, size_t n, const char *val);
int key_plain(const char *k);
void sh_unquote(char *s);
int vm_build_argv(const VM *v, char **argv, int maxargv, char pool[][PATHBUF],
                  int pooln, int background, const char *serial_dev);
int vm_argv_eq(char **a, int na, char **b, int nb);
int vm_save(VM *v);
void remember_rundir(const char *name, const char *disk);
int conf_find_by_vmname(const char *want, char *path_out, int pn,
                        char *name_norm, int nn);
int vm_load(const char *name);
int list_configs(char names[][64], int maxn);
const char *qemu_bin(const VM *v);
void vars_fd_path(const VM *v, char *out, int n);
int ensure_vars_fd(const char *path, long want, char *err, int errn);
int vm_vars_clear(const VM *v, char *err, int errn);
void suspend_path_for(const char *name, char *out, int n);
void suspend_mem_path(const char *name, char *out, int n);
int suspend_is_migrate(const char *name);
void paused_path_for(const char *name, char *out, int n);
int unix_sock_ok(const char *dir);
void sock_name(const char *name, char *out, int n);
void sock_dir_for(const char *name, const char *prefix, char *out, int n);
void qmp_path_for(const char *name, char *out, int n);
void vnc_path_for(const char *name, char *out, int n);
void pid_path_for(const char *name, char *out, int n);
void log_path_for(const VM *v, char *out, int n);
int read_pid(const char *name);
int pid_alive(int pid);
int qemu_alive(int pid);
int sock_connectable(const char *path);
int vm_state_of(const char *name, int pid);
int vm_running(const char *name);
int port_busy(int port);
int ssh_port_taken_by_other(int port, const char *self);
int vnc_port_taken_by_other(int port, const char *self);
void note_append(char *dst, int n, const char *msg);
void vm_share_hint(const VM *v, char *out, int n);
void note_join(char *out, int n);
int scan_port(int base, int span, int self_old, int is_vnc, const char *self);
void vm_fix_ports(VM *v);
int host_cores(void);
int host_avail_mb(void);
int split_args(char *s, char *out[], int max);
const char *qesc(const char *in);
int valid_addr(const char *s, char *why, int n);
int path_is_dir(const char *p);
int vm_validate(const VM *v, char *err, int errn);
int qmp_connect(const char *name, char *err, int errn);
int qmp_hmp(const char *name, const char *cmd, char *out, int on,
            char *err, int en);
int qmp_exec(const char *name, const char *json, char *reply, int rn,
             char *err, int errn);
int run_cmd(char *const argv[], char *out, int outn);
int disk_has_suspend(const char *hda);
int vm_start_background(VM *v, char *err, int errn);
int find_qemu_on_disk(const char *hda, int skip_pid, int *pid_out);
int vm_adopt_pid(const char *name, const char *hda);
int vm_state_of_disk(const char *name, int pid, const char *hda);
int proc_really_alive(int pid);
void proc_cmdline(int pid, char *out, int n);
int disk_conflict_guard(const VM *v);
void qemu_err_line(const char *name, char *out, int n);
void qemu_err_brief(const char *name, char *out, int n);
int wait_pid_gone(pid_t pid, int seconds);
void vm_forget_pid(const char *name);
void vm_poweroff(void);
void vm_force_stop(void);
int disk_is_qcow2(const char *p);
int suspend_mem_mb(void);
void vm_suspend(void);
int vm_suspend_supported(const VM *v, char *why, int n);
void vm_drop_suspend(void);

void sig_winch(int sig);
unsigned short mkatt(int fg, int bg, int bold, int rev);
int nattr(unsigned short a);
void ctop_fix(void);
void console_scroll(void);
void console_clr_eol(int mode);
void console_move(int dr, int dc);
void console_sgr(void);
int serial_write_all(int fd, const unsigned char *p, int n);
void console_feed(const unsigned char *p, int n);
void console_draw(WINDOW *w, const char *title);
void serial_sock_path(const char *name, char *out, int n);
int sock_connect_retry(const char *path, int ms, pid_t watch);
int vm_live_pid(VM *v);
void vm_start_foreground(VM *v);

extern WINDOW *g_top;
extern unsigned g_grey;
extern char g_status[512];
extern time_t g_status_at;
extern int g_status_err;
extern int g_keep_menu;
extern WINDOW *g_menu_w;

void force_palette(void);
void ui_init(void);
void ui_done(void);
int put_u8(WINDOW *w, int y, int x, const char *s, int maxw, int attr);
void close_win(WINDOW *w);
WINDOW *mkwin(const char *title, int h, int w);
void win_destroy(WINDOW *w);
void status_set(int err, const char *txt);
void status_clear(void);
int status_active(void);
void status_or_hint_at(WINDOW *w, int y, const char *hint);
void ui_msg(const char *fmt, ...);
void ui_note(const char *text);
int ui_confirm(const char *fmt, ...);
int ui_input(const char *title, const char *prompt, const char *def,
             char *out, int outlen, int secret);
int inline_text(WINDOW *w, int y, int x, const char *init,
                char *out, int outlen, int secret, int digits);
int item_danger(const char *s);
unsigned item_attr(const char *s);
int ui_menu_hdr(const char *title, const char *header,
                const char *const *items, int n);
int ui_menu(const char *title, const char *const *items, int n);
void ui_pager(const char *title, char *const *lines, int n);
int ent_cmp(const void *a, const void *b);
int ext_match(const char *name, const char *ext);
int scan_dir(const char *dir, const char *ext, FEnt **out);
void tty_line_msg(const char *msg);
void tty_line_clear(void);
void flash_err(const char *msg);
int ui_input_port(const char *what, int *val);
int ui_browse(const char *title, const char *start, const char *ext,
              char *out, int outlen, int dir_mode);
int find_index(const char *const *vals, int n, const char *val);
int pick_value(const char *title, const char *cur, const char *const *items,
               const char *const *vals, int n, char *dst, int dstn);
int ui_num(const char *title, const char *what, int min, int max, int step, int *val);
void menu_arch(void);
void menu_machine(void);
void menu_cpu(void);
void menu_cores(void);
void menu_threads(void);
void menu_mem(void);
void menu_gpu(void);
void menu_audio(void);
void menu_nic(void);
void boot_value(char *out, int n);
void menu_boot(void);
void menu_firmware(void);
void menu_display(void);
void menu_args(void);
void show_command(void);
void vm_monitor(void);
int shot_take(const char *name, char *out, int outn, char *err, int errn);
int png_from_ppm(const char *ppm, const char *png, char *err, int errn);
void menu_img(void);
const char *which_path(const char *name);
void vnc_text(const VM *v, char *out, int n);
long file_mb(const char *path);
void menu_env(void);
int dwidth(const char *s);
int len0(const char *s);
void short_path(const char *in, char *out, int n, int maxw);
void yellow_hint(WINDOW *w, int y, const char *text);
void put_right(WINDOW *w, int y, int right, const char *s, int attr);
int scan_cards(Card *cards, int maxn);
void draw_entry(WINDOW *w, int y, int x, int wid, const Card *c, int sel);
int fw_missing(void);
void firmware_screen(void);
void about_screen(void);
void draw_new_entry(WINDOW *w, int y, int x, int wid, int sel);
void rule(WINDOW *w, int y);
int name_ok(const char *s);
int new_vm_named(const char *name);
int create_disk_for_vm(const char *name, int gb, char *outpath, int outn);
int prompt_make_disk(const char *name);
void new_vm(void);
void hda_of_conf(const char *name, char *out, int n);
void vm_delete(const char *name);
void show_log(void);
void do_control(int which);
void vm_page(void);
void field_value(int id, char *out, int n);
void field_edit(int id);
int neg_value(const char *v);
int cfg_inline_edit(WINDOW *w, int y, int id);
void cfg_paint_row(WINDOW *w, int rowi, int idx, int selp);
void action_screen(void);
void home_paint_slot(WINDOW *w, int top, int rowi, int idx, Card *cards, int n,
                     int total, int wid, int sel);
void home_screen(void);

int name_safe(const char *n);
int cli_mode(int argc, char **argv);
void on_sigchld(int sig);
void on_term_signal(int sig);
void setup_reaper(void);
void startup_env_check(void);

#endif
