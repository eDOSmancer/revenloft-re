"""Run DOS tools of a Watcom installation under headless DOSBox-X.

The installation directory is mounted read-only as C: (WATCOM=C:\\, PATH=C:\\BIN, INCLUDE=C:\\H) and a work directory as D:
(the current directory); the configuration file lies in build/dos/, which no drive mounts (lane 4.X3: a program under
test cannot delete it).  One DOSBox-X process per call; the commands are the lines of a generated AUTOEXEC section.

Headless and without dialogs: SDL's dummy video and audio drivers (no window), `quit warning = false` (DOSBox-X asks
"You cannot quit DOSBox-X while running a program or game. Are you sure to quit anyway now?" - a kdialog / zenity
box on the desktop, or an endless y/n prompt on stdout without one - when it is told to quit while a DOS program
runs or a file is open, and the user's own configuration says `quit warning = auto`), and the time limit is
DOSBox-X's own `-time-limit` (a clean exit of the emulator, no signal); a session that a watchdog stops (`stop`, or
10 s past its limit) gets SIGTERM, then SIGKILL - by the PID of the DOSBox-X process itself, the only process started.
Several runs may go on at once (testrun.py -j, build.py -j): each has its own configuration file (`name`) and work
directory; with hold(lock) a thread runs its Python under a lock that run() releases while DOSBox-X runs.
"""
import os, re, subprocess, shutil, time, threading, contextlib

CONF = """[sdl]
output=surface
[dosbox]
quit warning = false
memsize=32
[cpu]
cycles=max
[mixer]
nosound=true
[midi]
mpu401=none
mididevice=none
[sblaster]
sbtype=none
[gus]
gus=false
[speaker]
pcspeaker=false
tandy=off
[autoexec]
@echo off
mount c "%(watcom)s" -ro
mount d "%(work)s"
set WATCOM=C:\\
set INCLUDE=C:\\H
set PATH=C:\\BIN
%(env)s
d:
%(commands)s
exit
"""

def dosbox():
    exe = os.environ.get('DOSBOX') or shutil.which('dosbox-x')
    if not exe: raise SystemExit('dosbox-x not found (set DOSBOX)')
    return exe

def _boost():
    """the preexec function of run(boost=True): best effort, no privileges needed.  A new session is a new scheduler
    autogroup (kernel.sched_autogroup_enabled), which shares the CPU with the other autogroups - the shells of other
    worktrees - as one; its nice and the process's own are set to the lowest value RLIMIT_NICE allows (20 - limit,
    at most -10) when that is below the present one.  Anything refused is left as it was.  The limit is read here, in the
    parent: the child (forked from a threaded process) only makes system calls"""
    import resource
    try: lo = max(-10, 20 - resource.getrlimit(resource.RLIMIT_NICE)[0])
    except (OSError, ValueError): lo = None
    cur = os.getpriority(os.PRIO_PROCESS, 0)
    def child():
        try: os.setsid()
        except OSError: pass
        if lo is None or lo >= cur: return
        try: os.setpriority(os.PRIO_PROCESS, 0, lo)
        except OSError: pass
        try:
            fd = os.open('/proc/self/autogroup', os.O_WRONLY)
            try: os.write(fd, str(lo).encode())
            finally: os.close(fd)
        except OSError: pass
    return child

_tl = threading.local()
SLOTS = None                 # a threading.Semaphore: at most that many DOSBox-X processes at once (testrun.py -j)

@contextlib.contextmanager
def hold(lock):
    """run the body with `lock` held, except while run() waits for a DOSBox-X process of this thread"""
    lock.acquire(); _tl.lock = lock
    try: yield
    finally: _tl.lock = None; lock.release()

def started():
    """the time the last DOSBox-X process of this thread was started (after waiting for a SLOTS place)"""
    return getattr(_tl, 'started', None)

def parallel(fns):
    """call the functions side by side, each in a thread of its own under the lock this thread holds (hold), which is
    released meanwhile; returns their results in order (the first exception is raised after all have ended)"""
    lock = getattr(_tl, 'lock', None); res = [None] * len(fns); err = []; me = threading.current_thread()
    def go(k):
        threading.current_thread().wid = '%s%d' % (getattr(me, 'wid', ''), k)
        try:
            if lock:
                with hold(lock): res[k] = fns[k]()
            else: res[k] = fns[k]()
        except BaseException as e: err.append(e)
    ts = [threading.Thread(target=go, args=(k,), daemon=True) for k in range(len(fns))]
    if lock: _tl.lock = None; lock.release()
    try:
        for x in ts: x.start()
        for x in ts: x.join()
    finally:
        if lock: lock.acquire(); _tl.lock = lock
    if err: raise err[0]
    return res

CONFDIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'build', 'dos')   # never mounted

def outside(path, mounts):
    """is path inside none of the host directories `mounts` (a DOS program can write there)?"""
    p = os.path.realpath(path)
    return not any(p == m or p.startswith(m.rstrip(os.sep) + os.sep) for m in (os.path.realpath(x) for x in mounts))

def run(watcom, work, commands, name='RUN', timeout=120, env=(), stop=None, boost=False):
    """commands: DOS command lines, run in `work` (D:\\).  The configuration file is written to build/dos/ (CONFDIR),
    which no drive mounts: a DOS program under test (a mutant's wild FCB delete, a `..` too many) cannot delete or
    overwrite it; C: (the Watcom installation) is mounted read-only.  A `mount X "path"` of the commands is checked the
    same way (the configuration must lie outside every mounted directory).
    stop: optional callable polled once a second; when it returns true the DOSBox-X process is terminated (a hang watchdog).
    boost: the hardware-timed tests (testrun.py, `slow`): the process gets the best scheduling an unprivileged user may
    give it (_boost: a session and so an autogroup of its own, nice as low as RLIMIT_NICE allows), so that jobs of
    other worktrees on the machine take less of its real time."""
    os.makedirs(CONFDIR, exist_ok=True)
    conf = os.path.join(CONFDIR, 'dosbox-%d-%s-%s.conf' % (os.getpid(), threading.get_ident(), name))
    mounted = [watcom, work] + re.findall(r'mount\s+\w\s+"([^"]+)"', '\n'.join(commands), re.I)
    if not outside(conf, mounted): raise SystemExit('dos.run: the configuration %s lies in a mounted directory' % conf)
    with open(conf, 'w') as f:
        f.write(CONF % dict(watcom=os.path.abspath(watcom), work=os.path.abspath(work),
                            env='\n'.join('set ' + e for e in env), commands='\n'.join(commands)))
    e = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    lock = getattr(_tl, 'lock', None); _tl.started = None
    if lock: lock.release()
    if SLOTS: SLOTS.acquire()
    try:
        cmd = [dosbox(), '-conf', conf, '-fastlaunch', '-time-limit', str(int(timeout))]
        pr = subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=e,
                              **(dict(preexec_fn=_boost()) if boost else {}))
        t0 = _tl.started = time.time()
        while True:
            try: pr.wait(1); break
            except subprocess.TimeoutExpired: pass
            if (stop is not None and stop()) or time.time() - t0 > timeout + 10:
                pr.terminate()                     # quit warning = false: DOSBox-X quits on SIGTERM without asking
                try: pr.wait(10)
                except subprocess.TimeoutExpired: pr.kill(); pr.wait()
                break
    finally:
        if SLOTS: SLOTS.release()
        if lock: lock.acquire()
        try: os.remove(conf)
        except OSError: pass                       # (removed by hand: the run itself cannot reach it)
