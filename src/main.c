#include <wups.h>
#include <coreinit/mutex.h>
#include <whb/log.h>
#include <whb/log_udp.h>
#include <stdint.h>
#include "rewrite.h"

WUPS_PLUGIN_NAME("JD Redirect");
WUPS_PLUGIN_DESCRIPTION("Redireciona os servidores Just Dance da Ubisoft para um servidor proprio");
WUPS_PLUGIN_VERSION("v0.1");
WUPS_PLUGIN_AUTHOR("Lucas");
WUPS_PLUGIN_LICENSE("GPL");

/* Valores padrao da libcurl */
#define OPT_URL        10002
#define OPT_VERIFYPEER 64
#define OPT_VERIFYHOST 81

#define MAX_HANDLES 64
#define URL_MAX     2048

static struct {
    void *handle;
    char url[URL_MAX];
} sSlots[MAX_HANDLES];
static OSMutex sMutex;

/* chamar sempre com o mutex travado */
static int find_slot(void *handle) {
    for (int i = 0; i < MAX_HANDLES; i++)
        if (sSlots[i].handle == handle) return i;
    return -1;
}

static void forget(void *handle) {
    OSLockMutex(&sMutex);
    int i = find_slot(handle);
    if (handle && i >= 0) sSlots[i].handle = NULL;
    OSUnlockMutex(&sMutex);
}

static int is_redirected(void *handle) {
    OSLockMutex(&sMutex);
    int r = handle && find_slot(handle) >= 0;
    OSUnlockMutex(&sMutex);
    return r;
}

/* a e b cobrem ponteiro/long (a) e curl_off_t de 64 bits (a:b) */
DECL_FUNCTION(int, curl_easy_setopt, void *handle, int option, uint32_t a, uint32_t b) {
    if (option == OPT_URL) {
        const char *url = (const char *) a;
        char newUrl[URL_MAX];
        if (rewrite_url(url, newUrl, sizeof(newUrl))) {
            OSLockMutex(&sMutex);
            int i = find_slot(handle);
            if (i < 0) i = find_slot(NULL);
            char *stored = NULL;
            if (i >= 0) {
                sSlots[i].handle = handle;
                memcpy(sSlots[i].url, newUrl, strlen(newUrl) + 1);
                stored = sSlots[i].url;
            }
            OSUnlockMutex(&sMutex);

            if (stored) {
                WHBLogPrintf("[JDRedirect] %s -> %s", url, stored);
                /* O console nao confia no certificado do seu servidor */
                real_curl_easy_setopt(handle, OPT_VERIFYPEER, 0, 0);
                real_curl_easy_setopt(handle, OPT_VERIFYHOST, 0, 0);
                return real_curl_easy_setopt(handle, option, (uint32_t) stored, b);
            }
            WHBLogPrintf("[JDRedirect] sem espaco para redirecionar %s", url);
        } else if (is_redirected(handle)) {
            /* handle reutilizado para outro site: volta a verificar */
            real_curl_easy_setopt(handle, OPT_VERIFYPEER, 1, 0);
            real_curl_easy_setopt(handle, OPT_VERIFYHOST, 2, 0);
            forget(handle);
        }
    } else if ((option == OPT_VERIFYPEER || option == OPT_VERIFYHOST) && is_redirected(handle)) {
        return real_curl_easy_setopt(handle, option, 0, 0);
    }
    return real_curl_easy_setopt(handle, option, a, b);
}

DECL_FUNCTION(void, curl_easy_cleanup, void *handle) {
    forget(handle);
    real_curl_easy_cleanup(handle);
}

DECL_FUNCTION(void, curl_easy_reset, void *handle) {
    forget(handle);
    real_curl_easy_reset(handle);
}

/* So diagnostico: mostra se o jogo resolve um dominio da Ubisoft */
DECL_FUNCTION(void *, gethostbyname, const char *name) {
    if (name && is_ubi_host(name, strlen(name)))
        WHBLogPrintf("[JDRedirect] DNS (gethostbyname): %s", name);
    return real_gethostbyname(name);
}

DECL_FUNCTION(int, getaddrinfo, const char *node, const char *service, const void *hints, void **res) {
    if (node && is_ubi_host(node, strlen(node)))
        WHBLogPrintf("[JDRedirect] DNS (getaddrinfo): %s", node);
    return real_getaddrinfo(node, service, hints, res);
}

WUPS_MUST_REPLACE(curl_easy_setopt, WUPS_LOADER_LIBRARY_NLIBCURL, curl_easy_setopt);
WUPS_MUST_REPLACE(curl_easy_cleanup, WUPS_LOADER_LIBRARY_NLIBCURL, curl_easy_cleanup);
WUPS_MUST_REPLACE(curl_easy_reset, WUPS_LOADER_LIBRARY_NLIBCURL, curl_easy_reset);
WUPS_MUST_REPLACE(gethostbyname, WUPS_LOADER_LIBRARY_NSYSNET, gethostbyname);
WUPS_MUST_REPLACE(getaddrinfo, WUPS_LOADER_LIBRARY_NSYSNET, getaddrinfo);

INITIALIZE_PLUGIN() {
    OSInitMutex(&sMutex);
}

ON_APPLICATION_START() {
    memset(sSlots, 0, sizeof(sSlots));
    WHBLogUdpInit();
}

ON_APPLICATION_ENDS() {
    WHBLogUdpDeinit();
}
