
#include <iostream>
#include <mysql.h>

int main() {

    MYSQL* conn = mysql_init(NULL);

    if (conn == NULL) {
        std::cout << "MySQL initialization failed!";
        return 1;
    }

    if (mysql_real_connect(
    conn,
    "localhost",
"healthcare_user",
"Healthcare@123",
"healthcare_db",
    3306,
    NULL,
    0
) == NULL)
    {

        std::cout << "Connection Failed: "
                  << mysql_error(conn);

        mysql_close(conn);
        return 1;
    }

    std::cout << "HealthCare+ MySQL Connected Successfully!";
    std::cout << "\nDatabase: healthcare_db";

    mysql_close(conn);

    return 0;
}
