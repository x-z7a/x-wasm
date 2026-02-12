package com.example;

import org.teavm.interop.Import;
import org.teavm.interop.Export;
import org.teavm.interop.Address;

public final class Guest {
    @Import(module = "xplm", name = "debug_string")
    private static native void debugString(int ptr, int len);

    private static final byte[] MSG = "[java] hello from TeaVM tick()\n".getBytes();

    @Export(name = "tick")
    public static void tick() {
        Address base = Address.ofData(MSG);
        debugString(base.toInt(), MSG.length);
    }
}
