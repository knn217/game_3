export module singleton;

export template<typename T>
class Singleton {
public:
    Singleton(){ this->_Singleton = static_cast<T*>(this); }
    ~Singleton() { assert(this->_Singleton); this->_Singleton = nullptr; }
    static T& _get_singleton() { assert(_Singleton); return *_Singleton; }
    static T* _get_singleton_ptr() { return _Singleton; }

protected:
    static inline T* _Singleton = nullptr;
    Singleton(const Singleton<T>&);
    Singleton& operator=(const Singleton<T>&);
};
