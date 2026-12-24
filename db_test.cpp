
#include <iostream>
#include <mysql.h>

using namespace std;

int main()
{
    MYSQL *conn = mysql_init(NULL);

    if (conn == NULL)
    {
        cout << "MySQL initialization failed!" << endl;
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
            0) == NULL)
    {
        cout << "Connection Failed: "
             << mysql_error(conn) << endl;

        mysql_close(conn);
        return 1;
    }

    cout << "HealthCare+ Connected Successfully!" << endl;
    cout << "Database: healthcare_db" << endl;

    mysql_close(conn);

    return 0;
}
