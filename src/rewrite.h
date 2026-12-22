#pragma once
#include <stdio.h>
#include <string.h>
#include <strings.h>

/* Troque aqui se o seu dominio mudar */
#define NEW_HOST "creative-darkblue-crab-06.hostingersite.com"

static const char *const BLOCKED_HOSTS[] = {
    "public-ubiservices.ubi.com",
    "msr-public-ubiservices.ubi.com",
    "public-ws-ubiservices.ubi.com",
    "jd.ubisoft.com",
    "phonescoring.jd.ubisoft.com",
    "v2.phonescoring.jd.ubisoft.com",
    "prod.just-dance.com",
    "jmcs-prod.just-dance.com",
    "jd-s3.cdn.ubi.com",
    "gaap.ubiservices.ubi.com",
};

static inline int is_ubi_host(const char *host, size_t len) {
    for (size_t i = 0; i < sizeof(BLOCKED_HOSTS) / sizeof(BLOCKED_HOSTS[0]); i++) {
        if (strlen(BLOCKED_HOSTS[i]) == len && strncasecmp(host, BLOCKED_HOSTS[i], len) == 0)
            return 1;
    }
    return 0;
}

/* Retorna 1 e preenche out com https://NEW_HOST/caminho se a URL for da Ubisoft */
static inline int rewrite_url(const char *url, char *out, size_t outSize) {
    if (!url) return 0;
    const char *sep  = strstr(url, "://");
    const char *auth = sep ? sep + 3 : url;
    size_t authLen   = strcspn(auth, "/?#");

    const char *host = auth;
    size_t hostLen   = authLen;
    const char *at   = (const char *) memchr(host, '@', hostLen);
    if (at) {
        hostLen -= (size_t) (at + 1 - host);
        host = at + 1;
    }
    const char *colon = (const char *) memchr(host, ':', hostLen);
    if (colon) hostLen = (size_t) (colon - host);

    if (!is_ubi_host(host, hostLen)) return 0;

    int n = snprintf(out, outSize, "https://%s%s", NEW_HOST, auth + authLen);
    return n > 0 && (size_t) n < outSize;
}
