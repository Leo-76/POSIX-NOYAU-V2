/* Line reader for the network database files. */
#include <string.h>
#include "db.h"

const char *px_hosts_path = "/etc/hosts";
const char *px_networks_path = "/etc/networks";
const char *px_protocols_path = "/etc/protocols";
const char *px_services_path = "/etc/services";
const char *px_resolv_path = "/etc/resolv.conf";
int px_dns_port = 53;

void px_db_open(struct px_db *db, const char *path, int keep_open)
{
    if (db->f == NULL)
        db->f = fopen(path, "re");
    else
        rewind(db->f);
    db->keep_open = keep_open;
}

int px_db_next(struct px_db *db, const char *path)
{
    if (db->f == NULL)
        db->f = fopen(path, "re");
    while (db->f != NULL && fgets(db->line, sizeof db->line, db->f) != NULL) {
        char *save = NULL;
        int n = 0;

        db->line[strcspn(db->line, "#\n")] = '\0';
        for (char *t = strtok_r(db->line, " \t\r", &save); t != NULL && n < PX_DB_TOKENS - 1;
             t = strtok_r(NULL, " \t\r", &save))
            db->token[n++] = t;
        db->token[n] = NULL;
        if (n != 0)
            return n;
    }
    return 0;
}

void px_db_close(struct px_db *db)
{
    if (db->f != NULL)
        fclose(db->f);
    db->f = NULL;
    db->keep_open = 0;
}
