package logparser;

/**
 * LogEntry.java
 *
 * Represents a single parsed entry from a log file.
 * Each entry stores its original line number (position in the file),
 * log level, and the full log text.
 */
public class LogEntry {

    private final int lineNumber;
    private final String level;
    private final String text;

    public LogEntry(int lineNumber, String level, String text) {
        this.lineNumber = lineNumber;
        this.level = level;
        this.text = text;
    }

    public int getLineNumber() {
        return lineNumber;
    }

    public String getLevel() {
        return level;
    }

    public String getText() {
        return text;
    }

    @Override
    public String toString() {
        return text;
    }
}
