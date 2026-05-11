package logparser;

import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Deque;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/**
 * LogParser.java
 *
 * Parses a structured log file and returns the most recently added entries
 * that match the requested log level(s).
 *
 * Log file format assumed:
 *   [LEVEL] timestamp source() : message
 *
 * A log entry may span multiple lines; subsequent lines that do NOT start
 * with a recognised level keyword are considered a continuation of the
 * previous entry.
 */
public class LogParser {

    /** All recognised log levels (lowercase). */
    private static final Set<String> VALID_LEVELS =
            new HashSet<>(Arrays.asList("error", "warning", "info", "debug"));

    // ------------------------------------------------------------------
    // Public API
    // ------------------------------------------------------------------

    /**
     * Parse the log file and return the most recent matching entries.
     *
     * @param filePath  Path to the log file.
     * @param numLines  Maximum number of matching entries to return.
     * @param levels    Set of log levels to include (must be non-empty).
     * @return          List of matching LogEntry objects, most recent first.
     * @throws LogParserException if the file path is invalid or levels are bad.
     */
    public List<LogEntry> parse(String filePath, int numLines, Set<String> levels)
            throws LogParserException {

        validateFilePath(filePath);
        validateLevels(levels);

        List<LogEntry> allEntries = readEntries(filePath);

        // Collect matching entries from the END of the file (most recent first)
        List<LogEntry> result = new ArrayList<>();
        for (int i = allEntries.size() - 1; i >= 0 && result.size() < numLines; i--) {
            LogEntry entry = allEntries.get(i);
            if (levels.contains(entry.getLevel())) {
                result.add(entry);
            }
        }
        return result;
    }

    // ------------------------------------------------------------------
    // Validation helpers
    // ------------------------------------------------------------------

    private void validateFilePath(String filePath) throws LogParserException {
        Path path = Paths.get(filePath);
        if (!Files.exists(path)) {
            throw new LogParserException("File not found: " + filePath);
        }
        if (!Files.isRegularFile(path)) {
            throw new LogParserException("Path is not a regular file: " + filePath);
        }
        if (!Files.isReadable(path)) {
            throw new LogParserException("File is not readable: " + filePath);
        }
    }

    private void validateLevels(Set<String> levels) throws LogParserException {
        if (levels == null || levels.isEmpty()) {
            throw new LogParserException("At least one log level must be specified.");
        }
        for (String level : levels) {
            if (!VALID_LEVELS.contains(level.toLowerCase())) {
                throw new LogParserException(
                        "Invalid log level: '" + level + "'. "
                        + "Valid values are: error, warning, info, debug.");
            }
        }
    }

    // ------------------------------------------------------------------
    // File reading
    // ------------------------------------------------------------------

    /**
     * Read the file line by line and group continuation lines into LogEntry
     * objects. Entries that do not start with a known log-level tag are
     * skipped (e.g. blank lines or unrecognised formats).
     */
    private List<LogEntry> readEntries(String filePath) throws LogParserException {
        List<LogEntry> entries = new ArrayList<>();
        try {
            List<String> lines = Files.readAllLines(Paths.get(filePath));

            StringBuilder currentText = null;
            String currentLevel = null;
            int currentLineNumber = -1;

            for (int i = 0; i < lines.size(); i++) {
                String line = lines.get(i);
                String detected = detectLevel(line);

                if (detected != null) {
                    // Save previous entry
                    if (currentLevel != null) {
                        entries.add(new LogEntry(currentLineNumber, currentLevel,
                                                 currentText.toString()));
                    }
                    currentLevel = detected;
                    currentLineNumber = i + 1;
                    currentText = new StringBuilder(line);
                } else if (currentText != null) {
                    // Continuation line
                    currentText.append("\n").append(line);
                }
                // Lines before the first recognised entry are discarded
            }

            // Don't forget the last entry
            if (currentLevel != null) {
                entries.add(new LogEntry(currentLineNumber, currentLevel,
                                         currentText.toString()));
            }

        } catch (IOException e) {
            throw new LogParserException("Error reading file: " + e.getMessage());
        }
        return entries;
    }

    /**
     * Detect the log level at the start of a line.
     * Handles formats like "[INFO]", "[DEBUG]", "INFO:", "ERROR " etc.
     *
     * @return lowercase level string, or null if the line has no recognised prefix.
     */
    private String detectLevel(String line) {
        if (line == null || line.isEmpty()) return null;
        String trimmed = line.trim();

        for (String level : VALID_LEVELS) {
            String upper = level.toUpperCase();
            // Match [LEVEL], [LEVEL] ..., LEVEL:, LEVEL ...
            if (trimmed.startsWith("[" + upper + "]")
                    || trimmed.toUpperCase().startsWith(upper + ":")
                    || trimmed.toUpperCase().startsWith(upper + " ")) {
                return level;
            }
        }
        return null;
    }
}
