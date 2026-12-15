/* test-hwheel.exe: does Wine deliver sideways scroll (WM_MOUSEHWHEEL) in screen coordinates, like Windows?
   It opens a window, moves the pointer to its centre, injects one vertical and one horizontal wheel event and prints
   the lParam of each. Fixed (fl wine-fixes): both show the same screen point. Wine's bug: WM_MOUSEHWHEEL shows the
   client point (or arrives as message 0xAE).
     Wine 11.23:              WM_MOUSEWHEEL (177,193)  WM_MOUSEHWHEEL (156,142)
     Wine 11.23 + wine-fixes: WM_MOUSEWHEEL (177,193)  WM_MOUSEHWHEEL (177,193)
   It moves the pointer: run it on a nested compositor (DISPLAY of a nested Hyprland) or expect the jump.
   Build like tools/build.sh does (imports: kernel32 GetStdHandle WriteFile ExitProcess Sleep GetModuleHandleA;
   user32 RegisterClassA CreateWindowExA PeekMessageA DispatchMessageA DefWindowProcA GetClientRect ClientToScreen
   SetCursorPos SetForegroundWindow SendInput wsprintfA GetCursorPos), then: fl wine /path/to/test-hwheel.exe */
typedef unsigned long long UP; typedef long long LP; typedef void *H;
typedef struct { long x, y; } PT; typedef struct { long l, t, r, b; } RC;
typedef struct { H hwnd; unsigned msg; UP w; LP l; unsigned time; PT pt; unsigned priv; } MSG;
typedef LP (*WNDPROC)(H, unsigned, UP, LP);
typedef struct { unsigned style; WNDPROC proc; int cls, wnd; H inst, icon, cursor, bg; const char *menu, *name; } WC;
typedef struct { unsigned type; unsigned pad; long dx, dy; unsigned data, flags, time; unsigned pad2; UP extra; } INPUT;
__declspec(dllimport) H GetStdHandle(unsigned); __declspec(dllimport) int WriteFile(H, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned); __declspec(dllimport) void Sleep(unsigned); __declspec(dllimport) H GetModuleHandleA(const char *);
__declspec(dllimport) unsigned short RegisterClassA(const WC *);
__declspec(dllimport) H CreateWindowExA(unsigned, const char *, const char *, unsigned, int, int, int, int, H, H, H, void *);
__declspec(dllimport) int PeekMessageA(MSG *, H, unsigned, unsigned, unsigned); __declspec(dllimport) LP DispatchMessageA(const MSG *);
__declspec(dllimport) LP DefWindowProcA(H, unsigned, UP, LP); __declspec(dllimport) int GetClientRect(H, RC *);
__declspec(dllimport) int ClientToScreen(H, PT *); __declspec(dllimport) int SetCursorPos(int, int);
__declspec(dllimport) int SetForegroundWindow(H); __declspec(dllimport) unsigned SendInput(unsigned, INPUT *, int);
__declspec(dllimport) int wsprintfA(char *, const char *, ...); __declspec(dllimport) int GetCursorPos(PT *);
static char buf[512]; static int n;
static void out(const char *s) { unsigned w; int l = 0; while (s[l]) l++; WriteFile(GetStdHandle((unsigned)-11), s, l, &w, 0); }
static LP proc(H h, unsigned m, UP w, LP l) {
  if (m == 0x020A || m == 0x020E || m == 0x00AE) {
    wsprintfA(buf, "msg=%s lParam=(%d,%d)\r\n", m == 0x020A ? "WM_MOUSEWHEEL " : m == 0x020E ? "WM_MOUSEHWHEEL" : "0xAE (NC hwheel)",
              (short)(l & 0xffff), (short)((l >> 16) & 0xffff));
    out(buf); n++; return 0;
  }
  return DefWindowProcA(h, m, w, l);
}
static void pump(int ms) { MSG m; for (int i = 0; i < ms / 10; i++) { while (PeekMessageA(&m, 0, 0, 0, 1)) DispatchMessageA(&m); Sleep(10); } }
void mainCRTStartup(void) {
  WC wc = {0}; wc.proc = proc; wc.inst = GetModuleHandleA(0); wc.name = "hwheeltest"; RegisterClassA(&wc);
  H h = CreateWindowExA(0, "hwheeltest", "hwheel test", 0x10CF0000 /* WS_OVERLAPPEDWINDOW|WS_VISIBLE */, 150, 120, 500, 360, 0, 0, wc.inst, 0);
  pump(1500); SetForegroundWindow(h); pump(300);
  RC rc; GetClientRect(h, &rc); PT c = { (rc.r - rc.l) / 2, (rc.b - rc.t) / 2 }; PT s = c; ClientToScreen(h, &s);
  SetCursorPos(s.x, s.y); pump(300); PT cur; GetCursorPos(&cur);
  wsprintfA(buf, "client centre (%d,%d) = screen (%d,%d), cursor (%d,%d)\r\n", c.x, c.y, s.x, s.y, cur.x, cur.y); out(buf);
  INPUT in[2] = {0}; in[0].type = in[1].type = 0; in[0].data = in[1].data = 120;
  in[0].flags = 0x0800 /* WHEEL */; in[1].flags = 0x01000 /* HWHEEL */;
  SendInput(2, in, sizeof(INPUT)); pump(1000);
  if (!n) out("no wheel messages arrived\r\n");
  ExitProcess(0);
}
