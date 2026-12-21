struct PacketPool {
    void *head;
    void *buffer;
    void *cursor;
    void *link;
    int pad10;
    unsigned short capacity;
    unsigned short used;
    int pending;
};

extern "C" void ot_pool_reset(PacketPool *pool);

extern "C" void ot_pool_init(PacketPool *pool, void *buffer, unsigned int size)
{
    pool->buffer = buffer;
    pool->capacity = size / 4;
    pool->pending = 0;
    ot_pool_reset(pool);
}

extern "C" void ot_pool_add_layer(PacketPool *pool, void *layer_node)
{
    struct Node {
        unsigned short key;
        unsigned short count;
        Node *next;
    };
    Node *node = (Node *)layer_node;
    Node *prev = 0;
    Node *next = (Node *)pool->head;
    int key = node->key;
    Node *cur;
    while ((cur = next) != 0) {
        next = cur->next;
        if (key < (int)cur->key)
            break;
        prev = cur;
    }
    node->next = 0;
    if (prev == 0)
        pool->head = node;
    else
        prev->next = node;
}

extern "C" void ot_pool_reset(PacketPool *pool)
{
    pool->head = 0;
    pool->cursor = 0;
    pool->used = 0;
}

struct PacketGroup {
    unsigned short reserved;
    unsigned short count;
    PacketGroup *next;
    unsigned int *words;
};

extern "C" void ot_pool_bind_layers(PacketPool *pool)
{
    PacketGroup *next = (PacketGroup *)pool->head;
    unsigned int *words = (unsigned int *)pool->link;
    PacketGroup *group;
    while ((group = next) != 0) {
        next = group->next;
        group->words = words;
        words += group->count;
    }
}
