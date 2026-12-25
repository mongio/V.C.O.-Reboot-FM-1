# Build LAB su Linux x86_64
Python 3.11+, GCC, Pillow, numpy, ziglang==0.13.0. Impostare JIELI_TOOLCHAIN e AC79_SDK, ad esempio con la procedura di https://github.com/mongio/mariotools/tree/main/jieli che verifica le impronte del toolchain 20260730.1 e dei tre file SDK. Nella radice dei sorgenti eseguire

    mkdir -p work/base/bsp
    tar xzf vendor/fm1-base.tar.gz -C work/base
    tar xzf vendor/felucca-bsp.tar.gz -C work/base/bsp
    cp fastmath-09.h work/base/include/fastmath.h
    (cd work && python3 base/tools/build.py vco --host && python3 base/tools/build.py vco)
    (cd editor && python3 build_core.py && python3 pack.py)
    flags="-O2 -DPLAT_HOST -DDDM_NO_PRIVATE -Iwork/base/include -Iwork/vco"
    for t in superpartner09 timbres09 listen09; do gcc $flags tests/$t.c -lm -o tests/$t; done
    tests/superpartner09
    tests/timbres09
    python3 tests/listen09.py
    for t in bravissimo-panel factory09 screen09; do work/vco/build/host/vco-studio_host tests/$t.txt; done

Il packer recupera le foto già ridimensionate dal vecchio HTML contenuto in dist. L'installer finale incorpora solo il nuovo firmware. Lo script browser09.py usa playwright e la variabile CHROMIUM per il percorso del browser. Eseguirlo dalla radice con una copia di prova.
