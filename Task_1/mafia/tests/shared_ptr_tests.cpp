#include <cassert>
#include <iostream>

#include "memory/shared_ptr.hpp"


// Команда для ручной компиляции тестов из корня проекта:
//
// g++ -std=c++20 -Iinclude tests/shared_ptr_tests.cpp -o shared_ptr_tests


// Проверяем пустой конструктор.
//
// SharedPtr без переданного объекта
// должен хранить nullptr.
void test_default_constructor()
{
    SharedPtr<int> p;

    assert(p.get() == nullptr);
}


// Проверяем создание SharedPtr
// из обычного динамически выделенного объекта.
void test_pointer_constructor()
{
    SharedPtr<int> p(new int(10));

    // Указатель существует.
    assert(p.get() != nullptr);

    // И хранит правильное значение.
    assert(*p == 10);
}


// Проверяем копирующий конструктор.
void test_copy_constructor()
{
    SharedPtr<int> p1(new int(10));

    // p2 становится ещё одним владельцем
    // того же объекта.
    SharedPtr<int> p2(p1);

    // Оба SharedPtr должны указывать
    // на один и тот же объект.
    assert(p1.get() == p2.get());

    assert(*p1 == 10);
    assert(*p2 == 10);

    // Изменяем объект через p2.
    *p2 = 20;

    // Если объект действительно общий,
    // изменение должно быть видно и через p1.
    assert(*p1 == 20);
}


// Проверяем копирующее присваивание.
void test_copy_assignment()
{
    // Изначально p1 и p2 владеют
    // двумя разными объектами.
    SharedPtr<int> p1(new int(10));
    SharedPtr<int> p2(new int(20));

    // После присваивания p2 должен отказаться
    // от старого объекта и начать владеть объектом p1.
    p2 = p1;

    assert(p1.get() == p2.get());
    assert(*p2 == 10);

    // Проверяем защиту от самоприсваивания.
    p1 = p1;

    // Объект после p1 = p1 должен остаться корректным.
    assert(*p1 == 10);
}


// Проверяем get().
void test_get()
{
    SharedPtr<int> p(new int(42));

    // Получаем обычный сырой указатель.
    int* raw = p.get();

    assert(raw != nullptr);
    assert(*raw == 42);

    // Изменяем объект через сырой указатель.
    *raw = 100;

    // SharedPtr должен видеть то же изменение,
    // потому что raw и p указывают на один объект.
    assert(*p == 100);
}


// Проверяем operator*.
void test_dereference()
{
    SharedPtr<int> p(new int(15));

    assert(*p == 15);

    // Через *p можно не только читать,
    // но и изменять объект.
    *p = 30;

    assert(*p == 30);
}


// Простой вспомогательный класс
// для проверки operator->.
struct TestObject {
    int value;

    void setValue(int new_value)
    {
        value = new_value;
    }
};


// Проверяем operator->.
void test_arrow_operator()
{
    SharedPtr<TestObject> p(new TestObject{10});

    // Через -> можно обращаться к полю объекта.
    assert(p->value == 10);

    // И вызывать его методы.
    p->setValue(50);

    assert(p->value == 50);
}


// Проверяем reset() без параметров.
void test_reset()
{
    SharedPtr<int> p(new int(10));

    assert(p.get() != nullptr);

    // Отказываемся от владения объектом.
    p.reset();

    // После этого SharedPtr должен быть пустым.
    assert(p.get() == nullptr);
}


// Проверяем reset(T*).
void test_reset_with_pointer()
{
    SharedPtr<int> p(new int(10));

    // Старый объект должен быть освобождён,
    // а SharedPtr начинает владеть новым.
    p.reset(new int(20));

    assert(p.get() != nullptr);
    assert(*p == 20);
}


// Проверяем swap().
void test_swap()
{
    SharedPtr<int> p1(new int(10));
    SharedPtr<int> p2(new int(20));

    // Меняем объекты, которыми они владеют.
    p1.swap(p2);

    assert(*p1 == 20);
    assert(*p2 == 10);
}


// Проверяем операции == и !=.
void test_comparison()
{
    SharedPtr<int> p1(new int(10));

    // p2 владеет тем же объектом.
    SharedPtr<int> p2(p1);

    // p3 владеет другим объектом,
    // хотя значение внутри такое же.
    SharedPtr<int> p3(new int(10));

    // p1 и p2 указывают на один объект.
    assert(p1 == p2);
    assert(!(p1 != p2));

    // Значения объектов одинаковы,
    // но адреса объектов разные.
    assert(p1 != p3);
    assert(!(p1 == p3));
}


// Специальный вспомогательный класс
// для проверки времени жизни объекта.
struct LifetimeObject {
    // Сколько объектов LifetimeObject
    // существует прямо сейчас.
    static int alive_count;

    LifetimeObject()
    {
        // При создании объекта увеличиваем счётчик.
        ++alive_count;
    }

    ~LifetimeObject()
    {
        // При уничтожении уменьшаем.
        --alive_count;
    }
};


// Изначально живых объектов нет.
int LifetimeObject::alive_count = 0;


// Проверяем главное свойство SharedPtr:
//
// объект должен существовать,
// пока есть хотя бы один владелец.
void test_object_lifetime()
{
    assert(LifetimeObject::alive_count == 0);

    {
        // Создаём объект и первого владельца.
        SharedPtr<LifetimeObject> p1(new LifetimeObject);

        // В памяти существует ровно один LifetimeObject.
        assert(LifetimeObject::alive_count == 1);

        {
            // Создаём второго владельца
            // того же самого объекта.
            SharedPtr<LifetimeObject> p2(p1);

            // Сам объект не копируется,
            // поэтому он всё ещё один.
            assert(LifetimeObject::alive_count == 1);
        }

        // p2 уже уничтожен,
        // но p1 всё ещё владеет объектом.
        //
        // Поэтому объект удалять ещё нельзя.
        assert(LifetimeObject::alive_count == 1);
    }

    // p1 тоже уничтожен.
    //
    // Владельцев больше нет,
    // значит объект должен быть удалён.
    assert(LifetimeObject::alive_count == 0);
}


// Точка входа тестовой программы.
//
// По очереди запускаем все тесты.
int main()
{
    test_default_constructor();
    test_pointer_constructor();
    test_copy_constructor();
    test_copy_assignment();

    test_get();

    test_dereference();
    test_arrow_operator();

    test_reset();
    test_reset_with_pointer();

    test_swap();
    test_comparison();

    test_object_lifetime();

    // Если программа дошла сюда,
    // ни один assert не сработал.
    std::cout << "All SharedPtr tests passed!\n";

    return 0;
}
