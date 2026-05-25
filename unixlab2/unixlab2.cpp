#include <iostream>
#include <thread>
#include <mutex>
#include <vector>
#include <chrono>
#include <random>

using namespace std;

const int NUM_PHILOSOPHERS = 5;

// виделки - кожна це м'ютекс (замок), який може тримати лише один філософ
vector<mutex> forks(NUM_PHILOSOPHERS);

// випадкова затримка від 500 до 2000 мс
void randomDelay()
{
    static random_device rd;
    static mt19937 gen(rd());
    uniform_int_distribution<> dist(500, 2000);
    this_thread::sleep_for(chrono::milliseconds(dist(gen)));
}

// коротка випадкова пауза щоб філософи не синхронізувались випадково
void shortDelay()
{
    static random_device rd;
    static mt19937 gen(rd());
    uniform_int_distribution<> dist(50, 200);
    this_thread::sleep_for(chrono::milliseconds(dist(gen)));
}

void think(int id)
{
    cout << "Philosopher " << id << " is thinking\n";
    randomDelay();
}

void eat(int id)
{
    cout << "Philosopher " << id << " is eating\n";
    randomDelay();
}

void philosopher(int id)
{
    // завжди беремо виделки в одному порядку (менша -> більша)
    // це гарантує що не буде deadlock
    int left = id;
    int right = (id + 1) % NUM_PHILOSOPHERS;
    int first = min(left, right);
    int second = max(left, right);

    while (true)
    {
        think(id);

        // намагаємось взяти обидві виделки
        // якщо не вийшло - відпускаємо і чекаємо трохи (захист від starvation)
        while (true)
        {
            if (forks[first].try_lock())
            {
                if (forks[second].try_lock())
                {
                    // вдалось взяти обидві - виходимо з циклу
                    break;
                }
                // другу не взяли — відпускаємо першу і чекаємо
                forks[first].unlock();
            }
            // пауза перед наступною спробою
            shortDelay();
        }

        eat(id);

        forks[second].unlock();
        forks[first].unlock();
    }
}

int main()
{
    vector<thread> philosophers;

    // запускаємо кожного філософа в окремому потоці
    for (int i = 0; i < NUM_PHILOSOPHERS; i++)
    {
        philosophers.emplace_back(philosopher, i);
    }

    for (auto& p : philosophers)
    {
        p.join();
    }

    return 0;
}