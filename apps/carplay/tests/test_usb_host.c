/* cp-app host test: how CpUsb.c picks the iPhone's CarPlay configuration and checks its NCM alternate setting,
 * against a pretend usbdi (usb_stub/sys/usbdi.h) and a pretend iPhone with configurations 5 (NCM 2/3) and 6
 * (USB Ethernet, NCM 3/4), as an iPhone 17 Pro Max on iOS 27.3.1 offers them after the CarPlay request.
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "../src/usb/CpUsb.c"

static int failures, checks;
static void check(int ok, const char* what)
{
    ++checks;
    printf("%s %s\n", ok ? "ok   " : "FAIL ", what);
    if (!ok)
        ++failures;
}

/* ---- the pretend iPhone ---- */
struct usbd_device { int unused; };
struct usbd_pipe { int unused; };
struct usbd_urb { unsigned status, request, type, value, index, len, actual; void* buf; };
struct usbd_desc_node { int unused; };

static unsigned g_top = 6;            /* its highest configuration */
static unsigned g_alt;                /* the data interface's alternate setting */
static int g_takes_select;            /* the stack's usbd_select_interface() reaches it */
static int g_answers_get = 1, g_takes_set = 1;
static unsigned g_submits, g_aborts;
static struct usbd_urb* g_io_urb;
static struct usbd_pipe* g_io_pipe;
static usbd_cbf_t g_io_done;
static void* g_io_ctx;
static unsigned g_sets, g_set_value, g_set_index, g_gets, g_ncm_index;

usbd_interface_descriptor_t* usbd_interface_descriptor(struct usbd_device* d, _Uint8t cfg, _Uint8t ifc, _Uint8t alt,
                                                       struct usbd_desc_node** node)
{
    static usbd_interface_descriptor_t i;
    const unsigned ctrl = cfg == 6 ? 3 : cfg == 5 ? 2 : 99;
    (void)d; (void)alt; (void)node;
    memset(&i, 0, sizeof(i));
    i.bInterfaceNumber = ifc;
    if (cfg > g_top || (ctrl == 99 ? ifc > 1 : ifc > ctrl + 3))
        return 0;
    if (ifc == 1 && cfg >= 3) {
        i.bInterfaceClass = 0xff; i.bInterfaceSubClass = 0xfe; i.bInterfaceProtocol = 2;
    } else if (ifc == ctrl || ifc == ctrl + 2) {      /* + 2: the hidden "Aux" function */
        i.bInterfaceClass = 0x02; i.bInterfaceSubClass = 0x0d;
    } else if (ifc == ctrl + 1 || ifc == ctrl + 3)
        i.bInterfaceClass = 0x0a;
    return &i;
}
usbd_configuration_descriptor_t* usbd_configuration_descriptor(struct usbd_device* d, _Uint8t cfg,
                                                               struct usbd_desc_node** node)
{
    static usbd_configuration_descriptor_t c;
    (void)d; (void)node;
    return cfg <= g_top ? &c : 0;
}
usbd_device_descriptor_t* usbd_device_descriptor(struct usbd_device* d, struct usbd_desc_node** n)
{
    static usbd_device_descriptor_t x;
    (void)d; (void)n;
    x.bNumConfigurations = (_Uint8t)g_top;
    return &x;
}
usbd_descriptors_t* usbd_parse_descriptors(struct usbd_device* d, struct usbd_desc_node* in, _Uint8t type, int k,
                                           struct usbd_desc_node** out)
{
    static usbd_descriptors_t e[2];
    (void)d; (void)in; (void)out;
    if (type == USB_DESC_DEVICE)
        return &e[0];
    if (type != USB_DESC_ENDPOINT || k > 1)
        return 0;
    e[k].endpoint.bEndpointAddress = k ? 0x07 : 0x88;
    e[k].endpoint.bmAttributes = 2;
    e[k].endpoint.wMaxPacketSize = 512;
    return &e[k];
}
int usbd_select_interface(struct usbd_device* d, _Uint8t ifc, _Uint8t alt)
{
    (void)d; (void)ifc;
    if (g_takes_select)
        g_alt = alt;
    return EOK;   /* the stack says so either way */
}
int usbd_setup_vendor(struct usbd_urb* u, _Uint32t flags, _Uint16t request, _Uint16t type, _Uint16t value,
                      _Uint16t index, void* p, _Uint32t n)
{
    (void)flags;
    u->request = request; u->type = type; u->value = value; u->index = index; u->buf = p; u->len = n;
    return EOK;
}
int usbd_io(struct usbd_urb* u, struct usbd_pipe* p, usbd_cbf_t f, void* h, _Uint32t t)
{
    (void)t;
    if (f) {   /* a bulk or interrupt transfer: stays until complete_io() or an abort */
        ++g_submits;
        g_io_urb = u; g_io_pipe = p; g_io_done = f; g_io_ctx = h;
        return EOK;
    }
    u->actual = 0;
    if (u->type == 0x81 && u->request == 0x0a) {
        ++g_gets;
        if (!g_answers_get)
            return EIO;
        *(unsigned char*)u->buf = (unsigned char)g_alt;
        u->actual = 1;
    } else if (u->type == 0x01 && u->request == 0x0b) {
        ++g_sets;
        g_set_value = u->value;
        g_set_index = u->index;
        if (!g_takes_set)
            return EIO;
        g_alt = u->value;
    } else if (u->type == 0x21 || u->type == 0xa1)
        g_ncm_index = u->type << 16 | u->index;
    return EOK;
}
int usbd_urb_status(struct usbd_urb* u, _Uint32t* s, _Uint32t* n)
{
    *s = u->status ? u->status : USBD_STATUS_CMP;
    *n = u->actual;
    return EOK;
}
static void complete_io(unsigned status, unsigned actual)
{
    g_io_urb->status = status;
    g_io_urb->actual = actual;
    g_io_done(g_io_urb, g_io_pipe, g_io_ctx);
}
struct usbd_urb* usbd_alloc_urb(struct usbd_urb* l) { (void)l; return calloc(1, sizeof(struct usbd_urb)); }
struct usbd_urb* usbd_free_urb(struct usbd_urb* u) { free(u); return 0; }
void* usbd_alloc(size_t n) { return calloc(1, n); }
void usbd_free(void* p) { free(p); }
int usbd_open_pipe(struct usbd_device* d, usbd_descriptors_t* e, struct usbd_pipe** p)
{
    static struct usbd_pipe x;
    (void)d; (void)e;
    *p = &x;
    return EOK;
}
int usbd_close_pipe(struct usbd_pipe* p) { (void)p; return EOK; }
int usbd_abort_pipe(struct usbd_pipe* p) { (void)p; ++g_aborts; complete_io(0x0a000000, 0); return EOK; }
int usbd_connect(usbd_connect_parm_t* p, struct usbd_connection** c) { (void)p; *c = 0; return EIO; }
int usbd_disconnect(struct usbd_connection* c) { (void)c; return EOK; }
int usbd_attach(struct usbd_connection* c, usbd_device_instance_t* i, size_t e, struct usbd_device** d)
{
    (void)c; (void)i; (void)e; *d = 0;
    return EIO;
}
int usbd_detach(struct usbd_device* d) { (void)d; return EOK; }
int usbd_select_config(struct usbd_device* d, _Uint8t c) { (void)d; (void)c; return EOK; }
char* usbd_string(struct usbd_device* d, _Uint8t i, int l) { (void)d; (void)i; (void)l; return 0; }
int usbd_setup_bulk(struct usbd_urb* u, _Uint32t f, void* p, _Uint32t n) { (void)u; (void)f; (void)p; (void)n; return EOK; }
int usbd_setup_interrupt(struct usbd_urb* u, _Uint32t f, void* p, _Uint32t n) { return usbd_setup_bulk(u, f, p, n); }

/* ---- */
static struct usbd_device g_phone;

static int open_ncm(struct usb* u, int select, unsigned alt, int get, int set)
{
    memset(u, 0, sizeof(*u));
    u->ntb_in = 16384;
    u->ncm_dev = &g_phone;
    if (find_carplay(u, &g_phone))
        return -1;
    g_takes_select = select;
    g_alt = alt;
    g_answers_get = get;
    g_takes_set = set;
    g_sets = g_gets = 0;
    return ncm_open(u);
}

int main(void)
{
    struct usb u;
    usb_prefer_config(0);
    memset(&u, 0, sizeof(u));
    check(find_carplay(&u, &g_phone) == 0 && u.cfg == 6 && u.mux_ifc == 1 && u.ncm_ctrl == 3 && u.ncm_data == 4,
          "highest configuration 6, NCM 3/4 (not the Aux function)");
    check(u.other_cfg == 5, "configuration 5 is the other one");
    usb_prefer_config(5);
    memset(&u, 0, sizeof(u));
    check(find_carplay(&u, &g_phone) == 0 && u.cfg == 5 && u.ncm_ctrl == 2 && u.ncm_data == 3 && u.other_cfg == 6,
          "preferred configuration 5, NCM 2/3, the other is 6");
    usb_prefer_config(u.other_cfg);
    memset(&u, 0, sizeof(u));
    check(find_carplay(&u, &g_phone) == 0 && u.cfg == 6 && u.other_cfg == 5, "and back to 6");
    usb_prefer_config(9);
    memset(&u, 0, sizeof(u));
    check(find_carplay(&u, &g_phone) == 0 && u.cfg == 6, "a preferred one that is not there: the highest");
    usb_prefer_config(0);
    g_top = 5;
    memset(&u, 0, sizeof(u));
    check(find_carplay(&u, &g_phone) == 0 && u.cfg == 5 && u.other_cfg == 0, "only configuration 5: no other one");
    g_top = 4;
    memset(&u, 0, sizeof(u));
    check(find_carplay(&u, &g_phone) != 0, "none before the CarPlay request");
    g_top = 6;

    check(open_ncm(&u, 1, 0, 1, 1) == 0 && g_alt == 1 && g_sets == 0, "alternate 1 already: no SET_INTERFACE");
    check(open_ncm(&u, 0, 0, 1, 1) == 0 && g_alt == 1 && g_sets == 1 && g_set_value == 1 && g_set_index == 4,
          "still at alternate 0: one SET_INTERFACE 1 to interface 4");
    check(open_ncm(&u, 0, 0, 0, 1) == 0 && g_sets == 1, "no answer: SET_INTERFACE all the same");
    check(open_ncm(&u, 0, 0, 1, 0) == 0 && g_sets == 1, "SET_INTERFACE refused: goes on");
    ncm_request(&g_phone, 0, 0x84, 0, 3, 0, 0);
    check(g_ncm_index == (0x21u << 16 | 3), "NCM class requests as before (out 21)");
    {
        unsigned char b[4];
        ncm_request(&g_phone, 1, 0x80, 0, 3, b, 4);
    }
    check(g_ncm_index == (0xa1u << 16 | 3), "NCM class requests as before (in a1)");
    {   /* the first frame waits until the iPhone reads, later ones are given up as before */
        unsigned actual = 0;
        unsigned char f[4] = {1, 2, 3, 4};
        g_submits = g_aborts = 0;
        u.ncm_out.patient = 1;
        check(usb_xfer(&u.ncm_out, f, 4, 20, &actual) == EAGAIN && usb_xfer(&u.ncm_out, f, 4, 20, &actual) == EAGAIN &&
                  g_submits == 1 && g_aborts == 0,
              "a patient write stays one transfer, not aborted");
        complete_io(USBD_STATUS_CMP, 4);
        check(usb_xfer(&u.ncm_out, f, 4, 20, &actual) == 0 && actual == 4 && g_submits == 1 && !u.ncm_out.pending,
              "and ends well once the iPhone reads");
        u.ncm_out.patient = 0;
        check(usb_xfer(&u.ncm_out, f, 4, 20, &actual) == ETIMEDOUT && g_aborts == 1, "any other write is aborted");
    }
    usb_prefer_config(0);
    printf("test_usb_host: %s (%d checks)\n", failures ? "FAILED" : "OK", checks);
    return failures != 0;
}
