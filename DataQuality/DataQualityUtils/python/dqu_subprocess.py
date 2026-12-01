# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

def _local_apply_core(func, args, q):
    import os
    try:
        q.put(func(*args))
    except Exception as e:
        q.put(e)
        os._exit(1)

def apply(func, args):
    from queue import Empty
    from multiprocessing import get_context
    from multiprocessing.managers import SyncManager

    # Default start method changed from fork to spawn in python 3.14.
    # Need to force it back.
    mpctx = get_context('fork')

    with SyncManager() as m:
        q = m.Queue()
        p = mpctx.Process(target=_local_apply_core, args=(func, args, q))
        p.start()
        p.join()
        print('Manager socket is', m.address)
        try:
            rv = q.get(False)
        except Empty:
            raise RuntimeError('daughter died while trying to execute %s%s' % (func.__name__, args))
        if isinstance(rv, BaseException):
            if isinstance(rv, SystemExit):
                print('SystemExit raised by daughter; ignoring')
                return None
            else:
                raise rv
    return rv
