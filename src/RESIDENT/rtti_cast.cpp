#include <stddef.h>
#include "rtti_cast.h"
#include "libgcc_new.h"

struct __user_type_info : public type_info {
    __user_type_info(const char *n) : type_info(n) {}

    virtual void *dcast(const type_info &, int, void *,
                        const type_info * = 0, void * = 0) const;
};

class __si_type_info : public __user_type_info {
    const __user_type_info &base;

public:
    __si_type_info(const char *n, const __user_type_info &b)
        : __user_type_info(n), base(b) {}

    virtual void *dcast(const type_info &, int, void *,
                        const type_info * = 0, void * = 0) const;
};

typedef unsigned int USItype __attribute__((mode(SI)));

struct __class_type_info : public __user_type_info {
    enum access { PUBLIC = 1, PROTECTED = 2, PRIVATE = 3 };

    struct base_info {
        const __user_type_info *base;
        USItype offset : 29;
        bool is_virtual : 1;
        access access : 2;
    };

    const base_info *base_list;
    size_t n_bases;

    __class_type_info(const char *name, const base_info *bl, size_t bn)
        : __user_type_info(name), base_list(bl), n_bases(bn) {}

    virtual void *dcast(const type_info &, int, void *,
                        const type_info * = 0, void * = 0) const;
};

type_info::~type_info()
{
}

extern "C" void
__rtti_class(void *addr, const char *name,
             const __class_type_info::base_info *bl, size_t bn)
{
    new (addr) __class_type_info(name, bl, bn);
}

extern "C" void
__rtti_si(void *addr, const char *n, const type_info *ti)
{
    new (addr) __si_type_info(n, static_cast<const __user_type_info &>(*ti));
}

extern "C" void
__rtti_user(void *addr, const char *name)
{
    new (addr) __user_type_info(name);
}

void *__user_type_info::dcast(const type_info &to, int, void *addr,
                              const type_info *, void *) const
{
    return (*this == to) ? addr : 0;
}

void *__si_type_info::dcast(const type_info &to, int require_public, void *addr,
                            const type_info *sub, void *subptr) const
{
    if (*this == to) {
        return addr;
    }
    return base.dcast(to, require_public, addr, sub, subptr);
}

void *__class_type_info::dcast(const type_info &desired, int is_public, void *objptr,
                               const type_info *sub, void *subptr) const
{
    if (*this == desired) {
        return objptr;
    }

    void *match_found = 0;
    for (int i = 0; i < n_bases; i++) {
        if (is_public && base_list[i].access != PUBLIC) {
            continue;
        }

        void *p = (char *)objptr + base_list[i].offset;
        if (base_list[i].is_virtual) {
            p = *(void **)p;
        }
        p = base_list[i].base->dcast(desired, is_public, p, sub, subptr);
        if (p) {
            if (match_found == 0) {
                match_found = p;
            } else if (match_found != p) {
                if (sub) {
                    const __user_type_info &d =
                        static_cast<const __user_type_info &>(desired);

                    void *os = d.dcast(*sub, 1, match_found);
                    void *ns = d.dcast(*sub, 1, p);

                    if (!((os == ns))) if (os == subptr) {
                        continue;
                    } else if (ns == subptr) {
                        match_found = p;
                        continue;
                    }
                }

                return 0;
            }
        }
    }

    return match_found;
}
