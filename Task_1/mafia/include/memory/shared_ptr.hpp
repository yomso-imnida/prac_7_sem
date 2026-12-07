#pragma once

#include <atomic>
#include <cstddef>


// Шаблонный класс собственного умного указателя.
// T - тип объекта, которым будет владеть SharedPtr.
template <typename T>
class SharedPtr {
private:
    // Обычный указатель на управляемый объект.
    T* ptr_;

    // Указатель на общий счётчик владельцев объекта.
    // Все копии одного SharedPtr хранят указатель
    // на один и тот же count_.
    std::atomic<std::size_t>* count_;

public:
    // Пустой SharedPtr.
    // Не владеет никаким объектом.
    SharedPtr()
        : ptr_(nullptr),
          count_(nullptr)
    {
    }

    // Создание SharedPtr из обычного указателя.
    //
    // Если ptr != nullptr:
    // - начинаем владеть объектом;
    // - создаём счётчик владельцев со значением 1.
    //
    // Если ptr == nullptr, SharedPtr остаётся пустым.
    explicit SharedPtr(T* ptr)
        : ptr_(ptr),
          count_(ptr != nullptr
                     ? new std::atomic<std::size_t>(1)
                     : nullptr)
    {
    }

    // Копирующий конструктор.
    //
    // Новый SharedPtr начинает владеть тем же объектом,
    // что и other.
    SharedPtr(const SharedPtr& other)
        : ptr_(other.ptr_),
          count_(other.count_)
    {
        // Если other не пустой,
        // появился ещё один владелец объекта.
        if (count_ != nullptr) {
            count_->fetch_add(1, std::memory_order_relaxed);
        }
    }

    // Деструктор.
    //
    // Когда конкретный SharedPtr уничтожается,
    // число владельцев объекта уменьшается.
    ~SharedPtr()
    {
        // Если SharedPtr пустой, освобождать нечего.
        if (count_ == nullptr) {
            return;
        }

        // Этот SharedPtr перестаёт владеть объектом.
        // Если владельцев больше не осталось,
        // удаляем и объект, и его счётчик.
        if (count_->fetch_sub(1, std::memory_order_acq_rel) == 1) {
            delete ptr_;
            delete count_;
        }
    }

    // Копирующее присваивание.
    //
    // Например:
    // p1 = p2;
    //
    // После присваивания p1 начинает владеть
    // тем же объектом, что и p2.
    SharedPtr& operator=(const SharedPtr& other)
    {
        // Проверяем самоприсваивание:
        //
        // p = p;
        //
        // В этом случае ничего делать не нужно.
        if (this == &other) {
            return *this;
        }

        // Сначала текущий SharedPtr должен отказаться
        // от объекта, которым он владел раньше.
        if (count_ != nullptr) {
            // Уменьшаем количество владельцев старого объекта.

            // Если владельцев старого объекта больше нет,
            // освобождаем память.
            if (count_->fetch_sub(1, std::memory_order_acq_rel) == 1) {
                delete ptr_;
                delete count_;
            }
        }

        // Начинаем указывать на тот же объект, что и other.
        ptr_ = other.ptr_;

        // И используем тот же общий счётчик.
        count_ = other.count_;

        // Если other не пустой,
        // добавляем нового владельца.
        if (count_ != nullptr) {
            count_->fetch_add(1, std::memory_order_relaxed);
        }

        // Возвращаем ссылку на текущий SharedPtr.
        // Благодаря этому возможно, например:
        //
        // a = b = c;
        return *this;
    }


    // Возвращает обычный указатель T*
    // на управляемый объект.
    //
    // Владение при этом не передаётся,
    // счётчик владельцев не меняется.
    T* get() const
    {
        return ptr_;
    }


    // Два SharedPtr считаются равными,
    // если указывают на один и тот же объект в памяти.
    bool operator==(const SharedPtr& other) const
    {
        return ptr_ == other.ptr_;
    }


    // Проверяет, что SharedPtr указывают
    // на разные объекты.
    bool operator!=(const SharedPtr& other) const
    {
        return ptr_ != other.ptr_;
    }


    // Оператор разыменования *.
    //
    // Позволяет обращаться к объекту как
    // через обычный указатель:
    //
    // SharedPtr<int> p(new int(5));
    // int value = *p;
    T& operator*() const
    {
        // Возвращается ссылка на объект T,
        // а не его копия.
        return *ptr_;
    }


    // Оператор ->.
    //
    // Позволяет обращаться к полям и методам объекта:
    //
    // p->method();
    T* operator->() const
    {
        return ptr_;
    }


    // Прекращает владение текущим объектом.
    //
    // После reset() этот SharedPtr становится пустым.
    void reset()
    {
        if (count_ != nullptr) {

            // Этот SharedPtr перестаёт быть владельцем.

            // Если он был последним владельцем,
            // объект необходимо удалить.
            if (count_->fetch_sub(1, std::memory_order_acq_rel) == 1) {
                delete ptr_;
                delete count_;
            }
        }

        // Текущий SharedPtr теперь пустой,
        // даже если объект продолжает существовать
        // благодаря другим SharedPtr.
        ptr_ = nullptr;
        count_ = nullptr;
    }


    // Прекращает владение старым объектом
    // и начинает владеть новым.
    void reset(T* ptr)
    {
        // Сначала освобождаем текущее владение.
        reset();

        // Если передан настоящий объект,
        // начинаем новое владение.
        if (ptr != nullptr) {
            ptr_ = ptr;

            // Для нового объекта создаётся
            // новый счётчик с одним владельцем.
            count_ = new std::atomic<std::size_t>(1);
        }
    }


    // Обменивает содержимое двух SharedPtr.
    //
    // Важно менять местами одновременно:
    // - ptr_
    // - count_
    //
    // Потому что счётчик относится именно
    // к соответствующему объекту.
    void swap(SharedPtr& other)
    {
        // Меняем указатели на объекты.
        T* tmp_ptr = ptr_;

        ptr_ = other.ptr_;
        other.ptr_ = tmp_ptr;


        // Меняем соответствующие им счётчики.
        std::atomic<std::size_t>* tmp_count = count_;

        count_ = other.count_;
        other.count_ = tmp_count;
    }
};
