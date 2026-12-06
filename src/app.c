#include "cqemukit.h"

void cpy_s(char *dst, size_t n, const char *src) {
    size_t i = 0;
    if (!dst || n == 0) return;
    if (src) { for (; src[i] && i + 1 < n; i++) dst[i] = src[i]; }
    dst[i] = '\0';
}

void fmt_to(char *dst, size_t n, const char *fmt, ...) {
    va_list ap;
    if (!dst || n == 0) return;
    va_start(ap, fmt);
    vsnprintf(dst, n, fmt, ap);
    va_end(ap);

    {
        size_t l = strlen(dst), k = l, cont = 0;
        while (k > 0 && ((unsigned char)dst[k - 1] & 0xC0) == 0x80) { k--; cont++; }
        if (k > 0) {
            unsigned char lead = (unsigned char)dst[k - 1];
            size_t need = lead < 0x80 ? 1 : (lead >= 0xF0 ? 4 : (lead >= 0xE0 ? 3 : (lead >= 0xC0 ? 2 : 0)));
            if (need == 0) dst[k - 1] = '\0';
            else if (cont + 1 < need) dst[k - 1] = '\0';
        } else if (cont) dst[0] = '\0';
        (void)l;
    }
}
void trim(char *s) {
    char *p = s;
    size_t n;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
}

int file_exists(const char *p) {
    return p && *p && access(p, R_OK) == 0;
}

int dir_exists(const char *p) {
    struct stat st;
    if (!p || !*p) return 0;
    if (stat(p, &st) != 0) return 0;
    return S_ISDIR(st.st_mode);
}

void ensure_dir(const char *p) {
    char tmp[PATHBUF];
    size_t i, n;
    fmt_to(tmp, sizeof tmp, "%s", p);
    n = strlen(tmp);
    for (i = 1; i < n; i++) {
        if (tmp[i] == '/') {
            tmp[i] = '\0';
            mkdir(tmp, 0755);
            tmp[i] = '/';
        }
    }
    mkdir(tmp, 0755);
}

const char *base_name(const char *p) {
    const char *s = strrchr(p, '/');
    return s ? s + 1 : p;
}

void fmt_bytes(char *out, size_t n, long long bytes) {
    if (bytes < 1024) fmt_to(out, n, "%lld B", bytes);
    else if (bytes < 1024LL * 1024) fmt_to(out, n, "%.1f KB", bytes / 1024.0);
    else if (bytes < 1024LL * 1024 * 1024) fmt_to(out, n, "%.1f MB", bytes / 1048576.0);
    else fmt_to(out, n, "%.1f GB", bytes / 1073741824.0);
}

static App g_app;

App *app_get(void) { return &g_app; }

int app_is_termux(void) {
    const char *p = getenv("PREFIX");
    if (p && strstr(p, "com.termux")) return 1;
    return dir_exists("/data/data/com.termux");
}

const char *app_legacy_conf(void) { return g_app.legacy; }

static void path_join(char *out, size_t n, const char *a, const char *b) {
    if (!b || !*b) fmt_to(out, n, "%s", a);
    else if (!a || !*a) fmt_to(out, n, "%s", b);
    else fmt_to(out, n, "%s/%s", a, b);
}

void app_init(const char *home_override) {
    const char *env;
    App *a = &g_app;

    memset(a, 0, sizeof *a);
    env = getenv("HOME");
    fmt_to(a->home, sizeof a->home, "%s", (env && *env) ? env : "/tmp");

    if (home_override && *home_override) {
        fmt_to(a->root, sizeof a->root, "%s", home_override);
    } else if ((env = getenv("CQEMUKIT_HOME")) != NULL && *env) {
        fmt_to(a->root, sizeof a->root, "%s", env);
    } else {
        path_join(a->root, sizeof a->root, a->home, "cqemukit");
    }

    {
        size_t l = strlen(a->root);
        while (l > 1 && a->root[l - 1] == '/') a->root[--l] = '\0';
    }
    path_join(a->conf, sizeof a->conf, a->root, "conf");
    path_join(a->firmware, sizeof a->firmware, a->root, "firmware");
    path_join(a->cache, sizeof a->cache, a->root, "cache");
    path_join(a->run, sizeof a->run, a->root, "run");
    path_join(a->legacy, sizeof a->legacy, a->home, "start");

    env = getenv("PREFIX");
    fmt_to(a->prefix, sizeof a->prefix, "%s", (env && *env) ? env : "/usr");
    a->termux = app_is_termux();

    ensure_dir(a->conf);
    ensure_dir(a->firmware);
    ensure_dir(a->cache);
    ensure_dir(a->run);
}

static int copy_no_clobber(const char *from, const char *to) {
    FILE *in, *ou;
    char buf[65536];
    size_t rd;
    if (!file_exists(from) || file_exists(to)) return 0;
    in = fopen(from, "rb");
    if (!in) return 0;
    ou = fopen(to, "wb");
    if (!ou) { fclose(in); return 0; }
    while ((rd = fread(buf, 1, sizeof buf, in)) > 0) {
        if (fwrite(buf, 1, rd, ou) != rd) { rd = 0; break; }
    }
    fclose(in);
    if (fclose(ou) != 0) { unlink(to); return 0; }
    return 1;
}

static int migrate_one_dir(const char *dir, int *count) {
    DIR *d;
    struct dirent *e;
    int moved = 0;
    d = opendir(dir);
    if (!d) return 0;
    while ((e = readdir(d)) != NULL) {
        size_t l = strlen(e->d_name);
        char from[PATHBUF], to[PATHBUF];
        if (l < 4) continue;
        if (strcmp(e->d_name + l - 3, ".sh") && strcmp(e->d_name + l - 3, ".vm")) continue;
        fmt_to(from, sizeof from, "%s/%s", dir, e->d_name);
        fmt_to(to, sizeof to, "%s/%s", CONF_DIR, e->d_name);
        if (copy_no_clobber(from, to)) moved++;
    }
    closedir(d);
    if (count) *count += moved;
    return moved;
}

static int migrate_firmware(int *count) {
    char old[PATHBUF];
    DIR *d;
    struct dirent *e;
    int moved = 0;

    fmt_to(old, sizeof old, "%s/.vvm/firmware", HOME_DIR);
    d = opendir(old);
    if (!d) return 0;
    while ((e = readdir(d)) != NULL) {
        char from[PATHBUF], to[PATHBUF];
        struct stat st;
        if (e->d_name[0] == '.') continue;
        fmt_to(from, sizeof from, "%s/%s", old, e->d_name);
        if (stat(from, &st) != 0 || !S_ISREG(st.st_mode)) continue;
        fmt_to(to, sizeof to, "%s/%s", FW_DIR, e->d_name);
        if (copy_no_clobber(from, to)) moved++;
    }
    closedir(d);
    if (count) *count += moved;
    return moved;
}

int app_migrate(void) {
    static int done;
    int count = 0;
    if (done) return 0;
    done = 1;
    migrate_one_dir(g_app.legacy, &count);
    migrate_one_dir(g_app.root, &count);
    {
        char old[PATHBUF];
        fmt_to(old, sizeof old, "%s/config", HOME_DIR);
        migrate_one_dir(old, &count);
    }
    migrate_firmware(&count);
    return count;
}

void migrate_configs(void) {
    (void)app_migrate();
}
