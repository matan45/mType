import * from "NetworkException.mt";

class ConnectionException extends NetworkException {
    public constructor(string msg) : super(msg) {
    }

    @Override
    public function toString(): string {
        return "ConnectionException: " + message;
    }
}
