#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <queue>
#include <ctime>
#include <string>

using namespace std;

// Структура для опису процесу
struct Process {
    int id;
    int arrivalTime;    // Час прибуття
    int burstTime;      // Час виконання (скільки треба CPU)
    int priority;       // Пріоритет (вище число = вищий пріоритет)

    // Змінні для розрахунків
    int remainingTime;  // Залишковий час (для Round Robin)
    int completionTime; // Час завершення
    int waitingTime;    // Час очікування
    int turnaroundTime; // Повний час перебування в системі
};

// Функція генерації процесів
vector<Process> generateProcesses(int count) {
    vector<Process> processes;
    srand(time(0)); // Ініціалізація генератора випадкових чисел

    for (int i = 0; i < count; i++) {
        Process p;
        p.id = i + 1;
        p.arrivalTime = rand() % 10;       // Прибуття від 0 до 9
        p.burstTime = 1 + rand() % 10;     // Виконання від 1 до 10
        p.priority = 1 + rand() % 5;       // Пріоритет від 1 до 5
        p.remainingTime = p.burstTime;
        processes.push_back(p);
    }
    return processes;
}

// Допоміжна функція для виводу таблиці
void printTable(const vector<Process>& processes, string algName) {
    cout << "\n--- " << algName << " ---\n";
    cout << left << setw(5) << "ID" << setw(10) << "Arrival" << setw(10) << "Burst"
        << setw(10) << "Prio" << setw(10) << "Exit" << setw(10) << "Turnaround" << setw(10) << "Waiting" << endl;

    double avgWait = 0, avgTurn = 0;

    for (const auto& p : processes) {
        cout << left << setw(5) << p.id
            << setw(10) << p.arrivalTime
            << setw(10) << p.burstTime
            << setw(10) << p.priority
            << setw(10) << p.completionTime
            << setw(10) << p.turnaroundTime
            << setw(10) << p.waitingTime << endl;

        avgWait += p.waitingTime;
        avgTurn += p.turnaroundTime;
    }

    cout << "Average Waiting Time: " << avgWait / processes.size() << endl;
    cout << "Average Turnaround Time: " << avgTurn / processes.size() << endl;
    cout << "--------------------------------\n";
}

// --- 1. FCFS (First-Come-First-Served) ---
void simulateFCFS(vector<Process> processes) {
    // Сортуємо за часом прибуття
    sort(processes.begin(), processes.end(), [](const Process& a, const Process& b) {
        return a.arrivalTime < b.arrivalTime;
        });

    int currentTime = 0;
    for (auto& p : processes) {
        if (currentTime < p.arrivalTime) {
            currentTime = p.arrivalTime;
        }

        p.completionTime = currentTime + p.burstTime;
        p.turnaroundTime = p.completionTime - p.arrivalTime;
        p.waitingTime = p.turnaroundTime - p.burstTime;

        currentTime += p.burstTime;
    }
    printTable(processes, "FCFS Algorithm");
}

// --- 2. Priority Scheduling (Non-preemptive) ---
void simulatePriority(vector<Process> processes) {
    int currentTime = 0;
    int completed = 0;
    int n = processes.size();
    vector<bool> isCompleted(n, false);
    vector<Process> resultProcesses = processes; // Копія для збереження результатів

    // Поки не виконаємо всі процеси
    while (completed < n) {
        int idx = -1;
        int maxPriority = -1;

        // Шукаємо процес, який вже прибув і має найвищий пріоритет
        for (int i = 0; i < n; i++) {
            if (resultProcesses[i].arrivalTime <= currentTime && !isCompleted[i]) {
                if (resultProcesses[i].priority > maxPriority) {
                    maxPriority = resultProcesses[i].priority;
                    idx = i;
                }
                // Якщо пріоритети рівні, беремо той, що прибув раніше (FCFS)
                else if (resultProcesses[i].priority == maxPriority) {
                    if (resultProcesses[i].arrivalTime < resultProcesses[idx].arrivalTime) {
                        idx = i;
                    }
                }
            }
        }

        if (idx != -1) {
            // Процес знайдено, виконуємо його
            currentTime += resultProcesses[idx].burstTime;
            resultProcesses[idx].completionTime = currentTime;
            resultProcesses[idx].turnaroundTime = resultProcesses[idx].completionTime - resultProcesses[idx].arrivalTime;
            resultProcesses[idx].waitingTime = resultProcesses[idx].turnaroundTime - resultProcesses[idx].burstTime;

            isCompleted[idx] = true;
            completed++;
        }
        else {
            // Якщо ніхто не прибув, рухаємо час вперед
            currentTime++;
        }
    }
    printTable(resultProcesses, "Priority Scheduling");
}

// --- 3. Round Robin (RR) ---
void simulateRoundRobin(vector<Process> processes, int quantum) {
    int currentTime = 0;
    int completed = 0;
    int n = processes.size();

    // Сортуємо початковий список за часом прибуття
    sort(processes.begin(), processes.end(), [](const Process& a, const Process& b) {
        return a.arrivalTime < b.arrivalTime;
        });

    queue<int> q;
    vector<bool> inQueue(n, false);

    // Додаємо перший процес (якщо він є на час 0)
    if (n > 0) {
        // Пропускаємо час, якщо перший процес прибуває не в 0
        if (processes[0].arrivalTime > currentTime) currentTime = processes[0].arrivalTime;
        q.push(0);
        inQueue[0] = true;
    }

    while (completed < n) {
        if (q.empty()) {
            // Якщо черга пуста, але процеси ще є - прокручуємо час
            currentTime++;
            for (int i = 0; i < n; i++) {
                if (processes[i].arrivalTime <= currentTime && !inQueue[i] && processes[i].remainingTime > 0) {
                    q.push(i);
                    inQueue[i] = true;
                }
            }
            continue;
        }

        int idx = q.front();
        q.pop();

        // Визначаємо час виконання в цьому кванті
        int execTime = min(quantum, processes[idx].remainingTime);

        processes[idx].remainingTime -= execTime;
        currentTime += execTime;

        // Перевіряємо, чи прибули нові процеси під час виконання цього
        for (int i = 0; i < n; i++) {
            if (processes[i].arrivalTime <= currentTime && !inQueue[i] && processes[i].remainingTime > 0 && i != idx) {
                q.push(i);
                inQueue[i] = true;
            }
        }

        // Якщо процес ще не закінчився, повертаємо його в кінець черги
        if (processes[idx].remainingTime > 0) {
            q.push(idx);
        }
        else {
            // Процес завершено
            processes[idx].completionTime = currentTime;
            processes[idx].turnaroundTime = processes[idx].completionTime - processes[idx].arrivalTime;
            processes[idx].waitingTime = processes[idx].turnaroundTime - processes[idx].burstTime;
            completed++;
        }
    }
    printTable(processes, "Round Robin (Quantum = " + to_string(quantum) + ")");
}

int main() {
    // 1. Генерація
    int count = 5; // Кількість процесів
    cout << "Generating " << count << " random processes..." << endl;
    vector<Process> processes = generateProcesses(count);

    // Вивід початкових даних
    cout << "Initial Processes Data:" << endl;
    cout << left << setw(5) << "ID" << setw(10) << "Arrival" << setw(10) << "Burst" << setw(10) << "Prio" << endl;
    for (const auto& p : processes) {
        cout << left << setw(5) << p.id << setw(10) << p.arrivalTime << setw(10) << p.burstTime << setw(10) << p.priority << endl;
    }

    // 2. Запуск симуляцій
    // Передаємо копію вектора (by value), щоб алгоритми не псували дані один одному
    simulateFCFS(processes);
    simulatePriority(processes);
    simulateRoundRobin(processes, 3); // Квант часу = 3

    system("pause");
    return 0;
}