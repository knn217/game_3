module;

// C++ standard
#include <cassert>

export module singleton;

export template<typename T>
class Singleton {
public:
    Singleton(){ this->_Singleton = static_cast<T*>(this); }
    ~Singleton() { assert(this->_Singleton); this->_Singleton = nullptr; }
    static T& _get_singleton() { _try_init(); return *_Singleton; }
    static T* _get_singleton_ptr() { _try_init(); return _Singleton; }
protected:
    static inline T* _Singleton = nullptr;
    Singleton(const Singleton<T>&);
    Singleton& operator=(const Singleton<T>&);
    Singleton& operator=(Singleton<T>&&);
private:
    struct T_Instance : public T {
        T_Instance() : T() {}
    };
    static void _try_init() { if (!_Singleton) _Singleton = new T_Instance; }
};
