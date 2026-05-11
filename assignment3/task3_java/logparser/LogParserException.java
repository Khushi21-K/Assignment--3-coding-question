package logparser;

/**
 * LogParserException.java
 *
 * Custom checked exception raised by the log parser for invalid input
 * (bad file path, unrecognised log level, etc.).
 */
public class LogParserException extends Exception {

    public LogParserException(String message) {
        super(message);
    }

    public LogParserException(String message, Throwable cause) {
        super(message, cause);
    }
}
