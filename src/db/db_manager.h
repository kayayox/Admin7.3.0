#ifndef DB_MANAGER_H
#define DB_MANAGER_H

#include <sqlite3.h>
#include <stdbool.h>

bool db_init(const char* path);
void db_close(void);
sqlite3* db_get_handle(void);  // Úsese con precaución

#endif // DB_MANAGER_H
