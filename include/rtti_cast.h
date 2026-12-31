#ifndef RTTI_CAST_H
#define RTTI_CAST_H

typedef unsigned int size_t;

extern "C++" {

class type_info {
private:
    type_info &operator=(const type_info &);
    type_info(const type_info &);

protected:
    type_info(const char *n) : _name(n) {}

    const char *_name;

public:
    virtual ~type_info();

    bool before(const type_info &arg) const;
    const char *name() const
    {
        return _name;
    }
    bool operator==(const type_info &arg) const;
    bool operator!=(const type_info &arg) const;
};

inline bool type_info::operator==(const type_info &arg) const
{
    return &arg == this;
}

inline bool type_info::operator!=(const type_info &arg) const
{
    return &arg != this;
}

}

#endif
