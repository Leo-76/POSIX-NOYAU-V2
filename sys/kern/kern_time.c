/* appels du temps : attentes, alarmes, horloges et minuteurs */
#include "k.h"
#include "kern_time.h"

static void lit_minuteur(struct minuteur *m, struct itimerspec *v)
{
    v->it_interval = en_temps(m->periode);
    v->it_value = en_temps(m->fin > tics ? m->fin - tics : 0);
}
static struct minuteur *minuteur(u64 i) { return i < TIMER_MAX && cur->minuteurs[i].pris ? &cur->minuteurs[i] : NULL; }

long temps_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    switch (c->rax) {
    case SYS_nanosleep: {
        struct timespec t;
        if (copyin(&t, a, sizeof t)) return -EFAULT;
        if (t.tv_sec < 0 || t.tv_nsec < 0 || t.tv_nsec >= 1000000000) return -EINVAL;
        if (d == 1) {                                  /* echeance absolue en temps reel */
            long but = t.tv_sec * HZ + (t.tv_nsec + 1000000000 / HZ - 1) / (1000000000 / HZ);
            while ((long)(heure_boot * HZ + heure_frac + tics) < but) {
                moi->reveil = tics + 1;                /* un tic a la fois : l'heure peut changer */
                int i = dormir(&moi->reveil);
                moi->reveil = 0;
                if (i) return -ERESTART_NOHAND;
            }
            return 0;
        }
        u64 fin = moi->sommeil ? moi->sommeil : tics + t.tv_sec * HZ + (t.tv_nsec + 1000000000 / HZ - 1) / (1000000000 / HZ);
        moi->sommeil = 0;
        while (tics < fin) {
            moi->reveil = fin;
            int i = dormir(&moi->reveil);
            moi->reveil = 0;
            if (i) {                                   /* signal : indique le temps restant */
                if (b) { u64 q = fin > tics ? fin - tics : 0; t.tv_sec = q / HZ; t.tv_nsec = (q % HZ) * (1000000000 / HZ); copyout(b, &t, sizeof t); }
                moi->sommeil = fin;
                return -ERESTART_NOHAND;
            }
        }
        return 0;
    }
    case SYS_getitimer: case SYS_setitimer: {
        /* struct itimerval : intervalle puis valeur, chacun en secondes et microsecondes */
        if (a > 2) return -EINVAL;
        u64 neuf[4] = { 0 }, ancien[4];
        if (c->rax == SYS_setitimer && b) {
            if (copyin(neuf, b, sizeof neuf)) return -EFAULT;
            if (neuf[1] >= 1000000 || neuf[3] >= 1000000 || neuf[0] > 100000000 || neuf[2] > 100000000) return -EINVAL;
        }
        u64 reste = a == 0 ? (cur->alarme > tics ? cur->alarme - tics : 0) : cur->it_reste[a - 1];
        u64 periode = a == 0 ? cur->alarme_periode : cur->it_periode[a - 1];
        ancien[0] = periode / HZ; ancien[1] = periode % HZ * (1000000 / HZ);
        ancien[2] = reste / HZ; ancien[3] = reste % HZ * (1000000 / HZ);
        u64 sortie = c->rax == SYS_getitimer ? b : d;
        if (sortie && copyout(sortie, ancien, sizeof ancien)) return -EFAULT;
        if (c->rax == SYS_setitimer && b) {
            u64 p = neuf[0] * HZ + (neuf[1] + 1000000 / HZ - 1) / (1000000 / HZ);
            u64 v = neuf[2] * HZ + (neuf[3] + 1000000 / HZ - 1) / (1000000 / HZ);
            if (a == 0) cur->alarme = v ? tics + v : 0, cur->alarme_periode = v ? p : 0;
            else cur->it_reste[a - 1] = v, cur->it_periode[a - 1] = v ? p : 0;
        }
        return 0;
    }
    case SYS_alarm: {
        long reste = cur->alarme > tics ? (long)((cur->alarme - tics + HZ - 1) / HZ) : 0;
        cur->alarme = a ? tics + a * HZ : 0; cur->alarme_periode = 0;
        return reste;
    }
    case SYS_clock_gettime: case SYS_clock_getres: {
        if (a > 3) return -EINVAL;   /* 0 temps reel, 1 monotone, 2 processeur du processus, 3 du fil */
        struct timespec t = { 0, 1000000000 / HZ };
        if (c->rax == SYS_clock_gettime) {
            t.tv_sec = a == 0 ? maintenant() : (time_t)(tics / HZ);
            t.tv_nsec = ((a == 0 ? tics + heure_frac : tics) % HZ) * (1000000000 / HZ);
            if (a >= 2) {
                u64 n = a == 2 ? cur->utime + cur->stime + cur->decal_cpu : moi->temps + moi->decal_temps;
                t.tv_sec = n / HZ; t.tv_nsec = (n % HZ) * (1000000000 / HZ);
            }
        } else if (!b) return 0;
        return copyout(b, &t, sizeof t);
    }
    case SYS_clock_settime: {
        struct timespec t;
        if (a != 0 && a != 2 && a != 3) return -EINVAL;
        if (copyin(&t, b, sizeof t)) return -EFAULT;
        if (t.tv_sec < 0 || t.tv_nsec < 0 || t.tv_nsec >= 1000000000) return -EINVAL;
        if (a) {                       /* horloge processeur du processus ou du fil : chacun regle la sienne */
            long n = t.tv_sec * HZ + t.tv_nsec / (1000000000 / HZ);
            if (a == 2) cur->decal_cpu = n - (long)(cur->utime + cur->stime);
            else moi->decal_temps = n - (long)moi->temps;
            return 0;
        }
        if (cur->euid) return -EPERM;
        long avant = heure_boot * HZ + heure_frac;
        long apres = t.tv_sec * HZ + t.tv_nsec / (1000000000 / HZ) - (long)tics;
        heure_boot = apres / HZ; heure_frac = apres % HZ;
        temps_horloge_change(apres - avant);
        return 0;
    }
    case SYS_times: {
        struct tms t = { cur->utime, cur->stime, cur->cutime, cur->cstime };
        if (a && copyout(a, &t, sizeof t)) return -EFAULT;
        return (long)tics;
    }
    case SYS_gettimeofday: {
        struct timeval t = { maintenant(), ((tics + heure_frac) % HZ) * (1000000 / HZ) };
        return copyout(a, &t, sizeof t);
    }
    case SYS_timer_create: {
        struct sigevent e = { SIGEV_SIGNAL, SIGALRM, { 0 }, 0, 0 };
        if (a > 1) return -EINVAL;
        if (b && copyin(&e, b, sizeof e)) return -EFAULT;
        if (e.sigev_notify != SIGEV_NONE && (e.sigev_notify != SIGEV_SIGNAL || e.sigev_signo < 1 || e.sigev_signo >= NSIG)) return -EINVAL;
        for (int i = 0; i < TIMER_MAX; i++) if (!cur->minuteurs[i].pris) {
            struct minuteur *m = &cur->minuteurs[i];
            memset(m, 0, sizeof *m);
            m->pris = 1; m->clock = (int)a; m->notifie = e.sigev_notify; m->signo = e.sigev_signo;
            if (b) m->valeur = e.sigev_value; else m->valeur.sival_int = i;
            return copyout(d, &i, sizeof i);
        }
        return -EAGAIN;
    }
    case SYS_timer_settime: {
        /* a : numero | drapeaux << 32 */
        struct minuteur *m = minuteur((u32)a); struct itimerspec v, o;
        if (!m) return -EINVAL;
        if (copyin(&v, b, sizeof v)) return -EFAULT;
        if (!delai_valide(&v.it_value) || !delai_valide(&v.it_interval)) return -EINVAL;
        lit_minuteur(m, &o);
        if (d && copyout(d, &o, sizeof o)) return -EFAULT;
        m->fin = 0; m->perdus = 0; m->absolu = m->clock == 0 && ((a >> 32) & TIMER_ABSTIME); m->periode = en_tics(&v.it_interval);
        if (v.it_value.tv_sec || v.it_value.tv_nsec) {
            u64 dans = en_tics(&v.it_value);
            if ((a >> 32) & TIMER_ABSTIME) {
                u64 ici = (m->clock == 0 ? (u64)heure_boot * HZ + heure_frac : 0) + tics;
                dans = dans > ici ? dans - ici : 0;
            }
            m->fin = tics + (dans ? dans : 1);
        }
        return 0;
    }
    case SYS_timer_gettime: {
        struct minuteur *m = minuteur(a); struct itimerspec v;
        if (!m) return -EINVAL;
        lit_minuteur(m, &v);
        return copyout(b, &v, sizeof v);
    }
    case SYS_timer_getoverrun: { struct minuteur *m = minuteur(a); return m ? m->perdus : -EINVAL; }
    case SYS_timer_delete: { struct minuteur *m = minuteur(a); if (!m) return -EINVAL; m->pris = 0; return 0; }
    }
    return -ENOSYS;
}
