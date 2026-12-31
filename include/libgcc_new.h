#ifndef LIBGCC_NEW_H
#define LIBGCC_NEW_H

#pragma interface "new"

typedef unsigned int size_t;

extern "C++" {

class exception {
public:
    exception() {}
    virtual ~exception() {}
    virtual const char *what() const;
};

class bad_alloc : public exception {
public:
    virtual const char *what() const throw()
    {
        return "bad_alloc";
    }
};

inline void *operator new(size_t, void *place) throw()
{
    return place;
}

}

#endif
