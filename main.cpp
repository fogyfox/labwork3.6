#include <iostream>
#include <string>
#include <pqxx/pqxx>

using namespace std;

// Функция для вывода результатов запроса в консоль
void printResults(pqxx::result& R) {
    if (R.empty()) {
        cout << "Записи не найдены." << endl;
        return;
    }
    for (auto const &row : R) {
        for (auto const &field : row) cout << field.c_str() << "\t";
        cout << endl;
    }
}

void displayTableContent(pqxx::work &W, string table_name) {
// Устанавливаем локаль, чтобы консоль корректно считала ширину UTF-8
    setlocale(LC_ALL, ""); 

    pqxx::result R = W.exec("SELECT * FROM " + table_name + " ORDER BY 1;");
    if (R.empty()) return;

    cout << "\nТАБЛИЦА: " << table_name << endl;

    const int col_width = 20;

    for (int col = 0; col < R.columns(); ++col) {
        cout << left << setw(col_width) << R.column_name(col);
    }
    cout << endl << string(R.columns() * col_width, '-') << endl;

    for (auto const &row : R) {
        for (int col = 0; col < R.columns(); ++col) {
            cout << left << setw(col_width) << row[col].c_str();
        }
        cout << endl;
    }
}

int main() {
    try {
        pqxx::connection C("dbname=students_db user=shreyber password=3462 hostaddr=127.0.0.1 port=5432");
        
        if (C.is_open()) {
            cout << "Успешное подключение к базе данных: " << C.dbname() << endl;
        }

        //1)Выведем всех студентов и их группы
        pqxx::work W(C);
        cout << "1) Список группы АБс-424: " << endl;
        pqxx::result R = W.exec(
            "SELECT s.full_name, g.name FROM students s "
            "JOIN groups g ON s.group_id = g.id "
            "WHERE g.name = 'АБс-424';"
        );
        printResults(R);
        W.commit();

        //2) Агрегатная функция (AVG)
        pqxx::work W2(C);
        pqxx::result R2 = W2.exec("SELECT AVG(score) as avg_score FROM grades WHERE student_id = 1;");
        cout << "\n2) Средний балл ученика Иван Иванов: " << R2[0][0].c_str() << endl;
        W2.commit();
        
        //4)Список всех предметов на определенной кафедре
        pqxx::work W3(C);
        cout << "\n3) Список дисциплин на кафедре АВТФ: " << endl;
        pqxx::result R3 = W3.exec(
            "SELECT DISTINCT c.name "
            "FROM courses c "
            "JOIN grades gr ON c.id = gr.course_id "
            "JOIN students s ON gr.student_id = s.id "
            "JOIN groups g ON s.group_id = g.id "
            "WHERE g.dept_id = 1;"
        );
        printResults(R3);
        W3.commit();
        
        //5)список учеников
        pqxx::work W4(C);
        cout << "\n4) Список групп: " << endl;
        pqxx::result R4 = W4.exec(
            "SELECT g.name, COUNT(s.id) "
            "FROM groups g "
            "LEFT JOIN students s ON g.id = s.group_id "
            "GROUP BY g.name "
            "HAVING COUNT(s.id) > 0; "
        );
        printResults(R4);
        W4.commit();

        pqxx::work W5(C);
        cout << "\n5) Список учеников c Фамилией 'Иванов': " << endl;
        pqxx::result R5 = W5.exec(
            "SELECT full_name "
            "FROM students "
            "WHERE full_name LIKE 'Иванов%';"
        );
        printResults(R5);
        W5.commit();


        pqxx::work W6(C);
        
        cout << "\n6) Список групп, где более 1-ого человека: " << endl;
        pqxx::result R6 = W6.exec(
            "SELECT g.name, COUNT(s.id) AS student_count "
            "FROM groups g "
            "JOIN students s ON g.id = s.group_id "
            "GROUP BY g.name "
            "HAVING COUNT(s.id) > 1;"
        );
        printResults(R6);
        W6.commit();  
        
        pqxx::work W7(C);
        cout << "\n7) Список должников: " << endl;
        pqxx::result R7 = W7.exec(
            "SELECT DISTINCT s.full_name, c.name as subject "
            "FROM students s "
            "JOIN grades gr ON s.id = gr.student_id "
            "JOIN courses c ON gr.course_id = c.id "
            "WHERE gr.score = 2;"
        );
        printResults(R7);
        W7.commit();   


        cout << "SQL-иньекции:" << endl;
        pqxx::work W8(C);
        cout << "8) Вывод ВСЕЙ таблицу (вместо одного)" << endl;
        pqxx::result R8 = W8.exec(
            "SELECT * FROM students WHERE full_name = '' OR 1=1 --';"
        );
        printResults(R8);
        W8.commit();        

        pqxx::work W9(C);
        cout << "9) Вывод ИНФОРМАЦИИ О СИСТЕМЕ ПОЛЬЗОВАТЕЛЯ" << endl;
        pqxx::result R9 = W9.exec("SELECT full_name FROM students WHERE full_name = '' UNION SELECT version() --");
        printResults(R9);
        W9.commit();

        pqxx::work W10(C);
        cout << "10) Программа замирает на 10 секунд" << endl;
        pqxx::result R10 = W10.exec("SELECT full_name FROM students WHERE full_name = 'Иван' AND (SELECT 1 FROM pg_sleep(10)) = 1 --'");
        printResults(R10);
        W10.commit();

        pqxx::work W11(C);

        // Список 5 таблиц
        vector<string> my_tables = {
            "departments", 
            "groups", 
            "students", 
            "courses", 
            "grades"
        };

        cout << "ВИЗУАЛИЗАЦИЯ БАЗЫ ДАННЫХ СТУДЕНТОВ" << endl;

        for (const string &table : my_tables) {
            displayTableContent(W11, table);
        }

        W11.commit();

    } catch (const exception &e) {
        cerr << "Ошибка: " << e.what() << endl;
        return 1;
    }

    return 0;
}


