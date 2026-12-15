static int interpolateClampedSegment(int x, int x0, int x1, int y0, int y1)
{
    if (x0 < 0)
        return -1;
    if (x <= x0)
        return y0;
    if (x >= x1)
        return y1;
    return y0 + (y1 - y0) * (x - x0) / (x1 - x0);
}

void ResamplePairedRpmCurves(int count, short *xs, short *ys, short *zs, short *outY, short *outZ)
{
    int x[64], y[64], z[64];
    int i, j, rpm;

    x[0] = y[0] = z[0] = -1;
    for (i = 0; i < count; i++) {
        x[i+1] = xs[i];
        y[i+1] = ys[i];
        z[i+1] = zs[i];
    }
    x[i+1] = -1;
    y[i+1] = -1;
    z[i+1] = -1;
    count++;
    j = 1;
    i = 0;
    while (i < 79) {
        rpm = i * 250;
        if (x[j] < rpm) {
            if (++j >= count)
                break;
        } else {
            outY[i] = interpolateClampedSegment(rpm, x[j-1], x[j], y[j-1], y[j]);
            outZ[i] = interpolateClampedSegment(rpm, x[j-1], x[j], z[j-1], z[j]);
            i++;
        }
    }
    for (; i < 80; i++) {
        outY[i] = -1;
        outZ[i] = -1;
    }
}

static const int s_missingRowValues[1] = { 0 };

int *LookupKeyedRowValues(void *data, int key)
{
    struct Table {
        short count;
        struct { int key; int values[17]; } rows[1];
    } *table = data;
    int i;
    for (i = 0; i < table->count; i++) {
        if (table->rows[i].key == key)
            return table->rows[i].values;
    }
    return (int *)s_missingRowValues;
}
