/* ping [-c nombre] [-s source] [-p passerelle] adresse : demandes d'echo par la carte filaire.
   Par defaut, l'adresse du noyau, sinon les reglages du reseau "user" de QEMU (masque /24). */
#include <libc.h>
#include <reseau_ip.h>

int main(int ac, char **av)
{
    uint8_t source[4] = { 10, 0, 2, 15 }, passerelle[4] = { 10, 0, 2, 2 }, cible[4], mac[6];
    int nombre = 3, i = 1;
    struct reseau_ip conf;                          /* si le noyau a une adresse (ifconfig, dhclient), la prendre */
    int fd = open("/dev/reseau", O_RDONLY);
    if (fd >= 0) {
        if (!syscall(SYS_ioctl, fd, RESEAU_LIT_IP, (long)&conf) && conf.adresse) {
            memcpy(source, &conf.adresse, 4);
            memcpy(passerelle, &conf.passerelle, 4);
        }
        close(fd);
    }
    for (; i + 1 < ac && av[i][0] == '-'; i += 2) {
        if (!strcmp(av[i], "-c")) nombre = atoi(av[i + 1]);
        else if (!strcmp(av[i], "-s")) { if (ip_lit(av[i + 1], source)) goto usage; }
        else if (!strcmp(av[i], "-p")) { if (ip_lit(av[i + 1], passerelle)) goto usage; }
        else goto usage;
    }
    if (i + 1 != ac || nombre < 1 || nombre > 1000 || ip_lit(av[i], cible)) goto usage;
    struct carte c;
    if (carte_ouvre(&c, source)) { perror("ping: /dev/reseau"); return 2; }
    const uint8_t *voisin = memcmp(cible, source, 3) ? passerelle : cible;
    if (arp_resout(&c, voisin, mac, 1000)) { printf("ping: %s : pas de reponse ARP\n", av[i]); return 1; }
    int recus = 0;
    for (int k = 1; k <= nombre; k++) {
        int ms = icmp_echo(&c, cible, mac, getpid(), k, 1000);
        if (ms < 0) printf("%s : rang %d, pas de reponse\n", av[i], k);
        else printf("%s : rang %d, %d ms\n", av[i], k, ms), recus++;
        if (k < nombre) sleep(1);
    }
    printf("%d envoyes, %d recus\n", nombre, recus);
    carte_ferme(&c);
    return !recus;
usage:
    dprintf(2, "usage: ping [-c nombre] [-s source] [-p passerelle] adresse\n");
    return 2;
}
