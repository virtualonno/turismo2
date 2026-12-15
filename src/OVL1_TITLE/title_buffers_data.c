/*
 * Zero-initialized title overlay buffers kept in .data (matching retail layout):
 *   g_title_ctx_buf: 40 KiB texture/font state context passed to title_ctx_setup().
 *   g_title_ot_mem:  68,160-byte ordering-table pool backing BaseMenu::m_ot_pool.
 */
unsigned char g_title_ctx_buf[40960] = { 0 };
unsigned char g_title_ot_mem[68160] = { 0 };
