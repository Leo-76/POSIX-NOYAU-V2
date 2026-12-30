# Chapitre 2

**2.1** Chaque définition est protégée par une macro de garde propre au type (`#ifndef _SIZE_T_DEFINED` …), ou les types sont définis dans un seul en-tête interne que les autres incluent. Depuis C11, répéter un `typedef` identique est aussi permis.

**2.2** Programme `ex2_2`.

**2.3** Programme `ex2_3` : si `sysconf` répond `LONG_MAX`, on prend la limite courante de `getrlimit(RLIMIT_NOFILE)`.
