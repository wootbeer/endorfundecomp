/* w32_filedlg.c: GetOpenFileName and GetSaveFileName for the port.
 *
 * Windows shows its common dialogs, with folders to browse. The port keeps the saved games in
 * one folder, SAVES in the user's folder (W:\SAVES), and shows a dialog of its own: the saved
 * games in a list, the name in a field, OK and Cancel. It works from the keyboard and a
 * gamepad alone: the arrows choose in the list, Enter (A) is OK, Escape (B) Cancel, and Save
 * fills in a new name, so a game can be saved without typing.
 */
#include <ctype.h>

#include "w32_internal.h"

#define SAVE_DIR "W:\\SAVES"

enum { ID_LIST = 100, ID_NAME = 101, ID_LABEL = 102 };

typedef struct FileDialog {
    OPENFILENAME *ofn;
    int save;
    char ext[8];          /* ".ESG", from the filter */
} FileDialog;

/* --- the template --------------------------------------------------------------------------- */

typedef struct Template {
    uint32_t words[512];  /* DWORD-aligned, as the items must be */
    size_t len;           /* bytes */
} Template;

static void put16(Template *t, unsigned v)
{
    BYTE *b = (BYTE *)t->words + t->len;
    b[0] = (BYTE)v;
    b[1] = (BYTE)(v >> 8);
    t->len += 2;
}

static void put32(Template *t, uint32_t v)
{
    put16(t, v & 0xffff);
    put16(t, v >> 16);
}

static void put_text(Template *t, const char *s)
{
    while (*s)
        put16(t, (unsigned char)*s++);
    put16(t, 0);
}

static void align4(Template *t)
{
    while (t->len & 3)
        put16(t, 0);
}

static void begin(Template *t, DWORD style, int n, int cx, int cy, const char *title)
{
    t->len = 0;
    put32(t, style);
    put32(t, 0);
    put16(t, (unsigned)n);
    put16(t, 0);
    put16(t, 0);
    put16(t, (unsigned)cx);
    put16(t, (unsigned)cy);
    put16(t, 0);          /* no menu */
    put16(t, 0);          /* the dialog class */
    put_text(t, title);
}

/* atom: 0x80 button, 0x81 edit, 0x82 static, 0x83 list box */
static void item(Template *t, unsigned atom, DWORD style, int x, int y, int cx, int cy, int id,
                 const char *text)
{
    align4(t);
    put32(t, style | WS_CHILD | WS_VISIBLE);
    put32(t, 0);
    put16(t, (unsigned)x);
    put16(t, (unsigned)y);
    put16(t, (unsigned)cx);
    put16(t, (unsigned)cy);
    put16(t, (unsigned)id);
    put16(t, 0xffff);
    put16(t, atom);
    put_text(t, text);
    put16(t, 0);          /* no creation data */
}

/* --- the dialog ----------------------------------------------------------------------------- */

static void clean_name(const char *in, char *out, size_t n)
{
    size_t k = 0;

    while (*in == ' ')
        in++;
    for (; *in && k < n - 1; in++)
        if (isalnum((unsigned char)*in) || *in == ' ' || *in == '-' || *in == '_')
            out[k++] = *in;
    while (k && out[k - 1] == ' ')
        k--;
    out[k] = 0;
}

static void full_name(const FileDialog *fd, const char *name, char *out, size_t n)
{
    size_t len = strlen(name), el = strlen(fd->ext);

    if (len > el && !strcasecmp(name + len - el, fd->ext))
        snprintf(out, n, "%s\\%s", SAVE_DIR, name);
    else
        snprintf(out, n, "%s\\%s%s", SAVE_DIR, name, fd->ext);
}

static int file_exists(const char *win)
{
    FILE *f = fopen(w32_path(win, 0), "rb");

    if (!f)
        return 0;
    fclose(f);
    return 1;
}

static void fill_list(HWND dlg, FileDialog *fd)
{
    char pattern[64], **names, name[MAX_PATH], *dot;
    HWND list = GetDlgItem(dlg, ID_LIST);
    int i, n;

    snprintf(pattern, sizeof pattern, "%s\\*%s", SAVE_DIR, fd->ext);
    n = w32_list_dir(pattern, &names);
    for (i = 0; i < n; i++) {
        snprintf(name, sizeof name, "%s", names[i]);
        dot = strrchr(name, '.');
        if (dot)
            *dot = 0;
        SendMessage(list, LB_ADDSTRING, 0, (LPARAM)name);
        free(names[i]);
    }
    free(names);
    if (n)
        SendMessage(list, LB_SETCURSEL, 0, 0);
}

/* Save: the first of SAVE1, SAVE2, ... not taken */
static void new_name(FileDialog *fd, char *out, size_t n)
{
    char full[MAX_PATH];
    int i;

    for (i = 1; i < 1000; i++) {
        snprintf(out, n, "SAVE%d", i);
        full_name(fd, out, full, sizeof full);
        if (!file_exists(full))
            return;
    }
}

static int finish(HWND dlg, FileDialog *fd)
{
    char typed[MAX_PATH], name[MAX_PATH], full[MAX_PATH];

    GetDlgItemText(dlg, ID_NAME, typed, sizeof typed);
    clean_name(typed, name, sizeof name);
    if (!name[0]) {
        MessageBeep(0);
        return 0;
    }
    full_name(fd, name, full, sizeof full);
    if (!fd->save && (fd->ofn->Flags & OFN_FILEMUSTEXIST) && !file_exists(full)) {
        MessageBox(dlg, "There is no saved game of that name.", "Play Saved Game", MB_OK);
        return 0;
    }
    if (fd->save && (fd->ofn->Flags & OFN_OVERWRITEPROMPT) && file_exists(full)) {
        char q[MAX_PATH + 64];
        snprintf(q, sizeof q, "%s already exists. Replace it?", name);
        if (MessageBox(dlg, q, "Save Game As", MB_YESNO) != IDYES)
            return 0;
    }
    if (strlen(full) >= fd->ofn->nMaxFile)
        return 0;
    strcpy(fd->ofn->lpstrFile, full);
    return 1;
}

static INT_PTR CALLBACK file_dialog_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp)
{
    FileDialog *fd = (FileDialog *)GetProp(dlg, "file_dialog");
    char text[MAX_PATH];
    int i;

    switch (msg) {
    case WM_INITDIALOG:
        fd = (FileDialog *)lp;
        SetProp(dlg, "file_dialog", (HANDLE)fd);
        fill_list(dlg, fd);
        SendDlgItemMessage(dlg, ID_NAME, EM_LIMITTEXT, 40, 0);
        if (fd->save) {
            new_name(fd, text, sizeof text);
            SetDlgItemText(dlg, ID_NAME, text);
            SendDlgItemMessage(dlg, ID_LIST, LB_SETCURSEL, (WPARAM)-1, 0);
            SetFocus(GetDlgItem(dlg, ID_NAME));
            SendDlgItemMessage(dlg, ID_NAME, EM_SETSEL, 0, -1);
        } else {
            i = (int)SendDlgItemMessage(dlg, ID_LIST, LB_GETCURSEL, 0, 0);
            if (i >= 0) {
                SendDlgItemMessage(dlg, ID_LIST, LB_GETTEXT, (WPARAM)i, (LPARAM)text);
                SetDlgItemText(dlg, ID_NAME, text);
            } else
                SetDlgItemText(dlg, ID_LABEL, "No saved games yet.");
            SetFocus(GetDlgItem(dlg, ID_LIST));
        }
        return FALSE;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDOK:
            if (finish(dlg, fd))
                EndDialog(dlg, IDOK);
            return TRUE;
        case IDCANCEL:
            EndDialog(dlg, IDCANCEL);
            return TRUE;
        case ID_LIST:
            i = (int)SendDlgItemMessage(dlg, ID_LIST, LB_GETCURSEL, 0, 0);
            if (i < 0)
                break;
            if (HIWORD(wp) == LBN_SELCHANGE || HIWORD(wp) == LBN_DBLCLK) {
                SendDlgItemMessage(dlg, ID_LIST, LB_GETTEXT, (WPARAM)i, (LPARAM)text);
                SetDlgItemText(dlg, ID_NAME, text);
            }
            if (HIWORD(wp) == LBN_DBLCLK && finish(dlg, fd))
                EndDialog(dlg, IDOK);
            return TRUE;
        }
        break;
    case WM_DESTROY:
        RemoveProp(dlg, "file_dialog");
        break;
    }
    return FALSE;
}

static BOOL file_dialog(OPENFILENAME *ofn, int save)
{
    FileDialog fd;
    Template t;
    const char *f, *star;

    if (!ofn || !ofn->lpstrFile || !ofn->nMaxFile)
        return FALSE;
    memset(&fd, 0, sizeof fd);
    fd.ofn = ofn;
    fd.save = save;
    /* the extension from the filter's first pattern ("Saved Games (*.ESG)\0*.ESG\0") */
    snprintf(fd.ext, sizeof fd.ext, ".ESG");
    f = ofn->lpstrFilter;
    if (f && (f += strlen(f) + 1) && (star = strchr(f, '.')) != NULL && strlen(star) < 8 &&
        !strchr(star, '*'))
        snprintf(fd.ext, sizeof fd.ext, "%s", star);

    begin(&t, WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_CENTER | WS_VISIBLE, 6,
          200, 150, save ? "Save Game As" : "Play Saved Game");
    item(&t, 0x82, SS_LEFT, 8, 6, 184, 10, ID_LABEL, "Saved games:");
    item(&t, 0x83, LBS_NOTIFY | WS_BORDER | WS_VSCROLL | WS_TABSTOP, 8, 18, 184, 78, ID_LIST,
         "");
    item(&t, 0x82, SS_LEFT, 8, 104, 30, 10, -1, "Name:");
    item(&t, 0x81, ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 40, 102, 152, 14, ID_NAME, "");
    item(&t, 0x80, BS_DEFPUSHBUTTON | WS_TABSTOP, 88, 126, 50, 16, IDOK,
         save ? "Save" : "Play");
    item(&t, 0x80, BS_PUSHBUTTON | WS_TABSTOP, 142, 126, 50, 16, IDCANCEL, "Cancel");
    return w32_DialogBoxIndirectParam(NULL, (LPCDLGTEMPLATE)t.words, ofn->hwndOwner,
                                      file_dialog_proc, (LPARAM)&fd) == IDOK;
}

BOOL w32_GetOpenFileName(OPENFILENAME *o) { return file_dialog(o, 0); }
BOOL w32_GetSaveFileName(OPENFILENAME *o) { return file_dialog(o, 1); }
