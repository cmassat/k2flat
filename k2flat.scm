;; Memory map of a k2flat program. README.md has the whole K2 map.
(define memories
  '((memory DirectPage (address (#x0100 . #x01ff)) (section registers ztiny))
    (memory Stack (address (#x1000 . #x1fff)) (section stack))
    (memory Boot (address (#x4000 . #x403f)) (section bootstub))
    (memory Low (address (#x4040 . #xbfff)) (section drvcode code))
    (memory Vector (address (#xfffc . #xfffd)) (section reset))
    ;; One memory for each bank: the CPU cannot run from one bank into the next, and
    ;; the linker would otherwise put a function across the boundary.
    ;; $010000-$011FFF is scratch while flat memory is switched on.
    (memory Code1 (address (#x012000 . #x01ffff))
            (section farcode switch cfar chuge cdata data_init_table ihuge ifar idata))
    (memory Code2 (address (#x020000 . #x02ffff))
            (section farcode switch cfar chuge cdata data_init_table ihuge ifar idata))
    (memory Code3 (address (#x030000 . #x03ffff))
            (section farcode switch cfar chuge cdata data_init_table ihuge ifar idata))
    (memory Data (address (#x108000 . #x17ffff))
            (section zhuge huge zfar far znear near zdata data heap))
    (block stack (size #x1000))
    (block heap (size #x8000))
    (base-address _DirectPageStart DirectPage 0)
    (base-address _NearBaseAddress Data 0)))
