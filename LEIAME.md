# JD Redirect (plugin Aroma / Wii U)

## Compilar
Sem instalar nada: envie esta pasta para um repositório no GitHub, abra a aba Actions
e baixe o artefato "JDRedirect".

Com Docker (dentro desta pasta):

    docker build -t jdbuild .
    docker run --rm -v "$PWD":/project jdbuild make

## Instalar
Copie JDRedirect.wps para sd:/wiiu/environments/aroma/plugins/ e reinicie o console.

## Ver o log
No PC, na mesma rede, escute a porta UDP 4405 (ex.: udplogserver do devkitPro, ou `nc -ul 4405`).

- "[JDRedirect] URL -> NOVA"  : redirecionou.
- so "DNS (...)" sem a seta   : o jogo nao usa a nlibcurl para esse dominio; o plugin nao redireciona esse caso.
- nada                        : o jogo usa outro caminho de rede.
