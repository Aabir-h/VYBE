#ifndef DYNARRAY_H
#define DYNARRAY_H

// Resizable array built with new/delete. This is not std::vector.
template <typename T>
class DynArray {
    T* data;
    int n;
    int cap;

    void grow() {
        int nc = (cap == 0) ? 8 : cap * 2;
        T* fresh = new T[nc];
        for (int i = 0; i < n; i++) fresh[i] = data[i];
        delete[] data;
        data = fresh;
        cap = nc;
    }

public:
    DynArray() : data(0), n(0), cap(0) {}

    ~DynArray() { delete[] data; }

    DynArray(const DynArray&) = delete;
    DynArray& operator=(const DynArray&) = delete;

    void clear() { n = 0; }

    int size() const { return n; }

    bool empty() const { return n == 0; }

    T& operator[](int i) { return data[i]; }

    const T& operator[](int i) const { return data[i]; }

    void push(const T& value) {
        if (n >= cap) grow();
        data[n] = value;
        n++;
    }

    void removeAt(int index) {
        if (index < 0 || index >= n) return;
        for (int i = index; i < n - 1; i++) data[i] = data[i + 1];
        n--;
    }
};

#endif
