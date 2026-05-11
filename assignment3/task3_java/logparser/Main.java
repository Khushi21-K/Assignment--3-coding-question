package logparser;

import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.stream.Collectors;

/**
 * Main.java
 *
 * Entry point for the log parser utility.
 *
 * Usage:
 *   java -cp . logparser.Main <file_path> [num_lines] [level1,level2,...]
 *
 * Examples:
 *   java -cp . logparser.Main Log_19_10_17_11_42_01.log
 *   java -cp . logparser.Main Log_19_10_17_11_42_01.log 5
 *   java -cp . logparser.Main Log_19_10_17_11_42_01.log 5 error,warning
 *   java -cp . logparser.Main Log_19_10_17_11_42_01.log 20 info,debug
 */
public class Main {

    private static final int    DEFAULT_NUM_LINES = 10;
    private static final String DEFAULT_LEVEL     = "error";

    public static void main(String[] args) {
        // ---- Argument parsing ----
        if (args.length < 1) {
            System.err.println("[Error] File path argument is required.");
            System.err.println("Usage: java -cp . logparser.Main <file_path> [num_lines] [levels]");
            System.exit(1);
        }

        String filePath = args[0];

        int numLines = DEFAULT_NUM_LINES;
        if (args.length >= 2) {
            try {
                numLines = Integer.parseInt(args[1]);
                if (numLines <= 0) throw new NumberFormatException();
            } catch (NumberFormatException e) {
                System.err.println("[Error] num_lines must be a positive integer. Got: " + args[1]);
                System.exit(1);
            }
        }

        Set<String> levels;
        if (args.length >= 3) {
            levels = Arrays.stream(args[2].split(","))
                           .map(String::trim)
                           .map(String::toLowerCase)
                           .filter(s -> !s.isEmpty())
                           .collect(Collectors.toSet());
        } else {
            levels = new HashSet<>();
            levels.add(DEFAULT_LEVEL);
        }

        // ---- Run parser ----
        LogParser parser = new LogParser();
        try {
            List<LogEntry> results = parser.parse(filePath, numLines, levels);

            if (results.isEmpty()) {
                System.out.println("No matching log entries found.");
            } else {
                System.out.println("Showing " + results.size()
                                   + " most recent entry/entries for level(s): "
                                   + levels + "\n");
                System.out.println("=".repeat(80));
                for (LogEntry entry : results) {
                    System.out.println(entry.getText());
                    System.out.println("-".repeat(80));
                }
            }

        } catch (LogParserException e) {
            System.err.println("[Error] " + e.getMessage());
            System.exit(1);
        }
    }
}
