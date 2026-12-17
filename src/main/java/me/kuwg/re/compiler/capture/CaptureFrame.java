package me.kuwg.re.compiler.capture;

import me.kuwg.re.compiler.variable.RVariable;

import java.util.*;

public final class CaptureFrame {
    public record Capture(RVariable source, RVariable local) {}

    private final CaptureFrame parent;
    private final Stack<Map<String, RVariable>> outer;
    public final Stack<Map<String, RVariable>> inner;
    private final Map<String, CaptureFrame.Capture> captures = new LinkedHashMap<>();

    public CaptureFrame(CaptureFrame parent, Stack<Map<String, RVariable>> outer, Stack<Map<String, RVariable>> inner) {
        this.parent = parent;
        this.outer = outer;
        this.inner = inner;
    }

    public RVariable resolve(String name) {
        CaptureFrame.Capture existing = captures.get(name);
        if (existing != null) return existing.local();

        RVariable source = null;
        for (int i = outer.size() - 1; i >= 0 && source == null; i--) {
            source = outer.get(i).get(name);
        }

        if (source == null && parent != null && parent.inner == outer) {
            source = parent.resolve(name);
        }

        if (source == null) return null;

        String addr = "%cap." + captures.size();
        RVariable local = new RVariable(source.name(), source.mutable(), true, source.type(), addr, addr, null);
        captures.put(name, new CaptureFrame.Capture(source, local));
        return local;
    }

    public List<CaptureFrame.Capture> captures() {
        return new ArrayList<>(captures.values());
    }
}