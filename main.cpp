//Potiekhina Valeriia K-27, var4
#include <coroutine>
#include <iostream>
#include <random>
#include <optional>
#include <queue>

using namespace std;

struct OddStopper {
    int candidate;

    bool await_ready() const noexcept {
        return (candidate % 2 == 0); 
    }

    void await_suspend(coroutine_handle<>) const noexcept {

    }

    void await_resume() const noexcept {}
};


template <typename T>
struct DataStream {
    struct promise_type {
        T data; 

        DataStream get_return_object() {
            return DataStream{ coroutine_handle<promise_type>::from_promise(*this) };
        }

        suspend_always initial_suspend() { return {}; }
        suspend_always final_suspend() noexcept { return {}; }
        suspend_never yield_value(T val) {
            data = val;
            return {};
        }

        void unhandled_exception() { std::terminate(); }
        void return_void() {}
    };

    using HandleType = coroutine_handle<promise_type>;
    HandleType m_handle; 

    DataStream(HandleType h) : m_handle(h) {}
    
    ~DataStream() { 
        if (m_handle) m_handle.destroy(); 
    }

    DataStream(const DataStream&) = delete;
    
    DataStream(DataStream&& other) noexcept : m_handle(other.m_handle) { 
        other.m_handle = nullptr; 
    }

    optional<T> step() {
        if (!m_handle || m_handle.done()) {
            return nullopt;
        }
        m_handle.resume();
        
        if (m_handle.done()) {
            return nullopt;
        }
        return m_handle.promise().data;
    }
};

DataStream<int> run_rng_process(int low, int high, queue<int>& buffer)
{
    random_device rd;
    mt19937 rng_engine(rd()); 
    uniform_int_distribution<> range(low, high);
    
    for (;;)
    {
        int num = range(rng_engine);

        buffer.push(num);
        
        if (num % 2 == 0) {
            cout << "   [Internal]: Generated EVEN number " << num << " -> added to queue, continuing...\n";
        }

        co_yield num;

        co_await OddStopper{num};
    }
}

int main()
{
    const int START = 1;
    const int END = 256;
    const int REQUIRED_ODDS = 5; 

    queue<int> results_queue; 

    cout << "--- STARTING ---\n";

    auto stream = run_rng_process(START, END, results_queue);

    int counter = 0;
    optional<int> captured_val;

    while (counter < REQUIRED_ODDS && (captured_val = stream.step()))
    {
        counter++;
        cout << "#" << counter << " [Main]: Coroutine yielded ODD number: " << captured_val.value() << "\n";
        cout << "----------------------------------------\n";
    }

    cout << "\nfinished.\n";
    
    cout << "Queue dump (Size: " << results_queue.size() << "): ";
    while(!results_queue.empty()) {
        cout << results_queue.front() << " ";
        results_queue.pop();
    }
    cout << "\n--- END ---\n";

    return 0;
}