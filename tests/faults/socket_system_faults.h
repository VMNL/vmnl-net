/**
 * \file socket_system_faults.h
 * \brief Failures of the system calls of the sockets, for the cases that no real run triggers, and their number of calls.
 *
 * The linker sends the calls of each system function below to a wrapper, through its `--wrap` option, on Linux with the static library only.
 * A wrapper counts its calls, fails while its fault is armed, and calls the system otherwise.
 */

#ifndef VMNL_NET_SOCKET_SYSTEM_FAULTS_H
#define VMNL_NET_SOCKET_SYSTEM_FAULTS_H

/**
 * \brief Failure armed on one system function, and the calls of the function.
 */
struct SystemFault {
    int nfailures; /*!< Calls left to fail, 1 once armed and 0 after the failure. */
    int skip; /*!< Calls that still reach the system before the failure. */
    int result; /*!< Result of the failing call. */
    int error; /*!< errno of the failing call. */
    int ncalls; /*!< Calls of the function, failed ones included, for a test that sets it to 0 then counts them. */
};

extern struct SystemFault setsockopt_fault; /*!< Failure of setsockopt(). */
extern struct SystemFault getsockopt_fault; /*!< Failure of getsockopt(). */
extern struct SystemFault getsockname_fault; /*!< Failure of getsockname(). */
extern struct SystemFault getpeername_fault; /*!< Failure of getpeername(). */
extern struct SystemFault listen_fault; /*!< Failure of listen(). */
extern struct SystemFault poll_fault; /*!< Failure of poll(). */
extern struct SystemFault shutdown_fault; /*!< Failure of shutdown(). */
extern struct SystemFault sendmsg_fault; /*!< Failure of sendmsg(). */

/**
 * \brief Makes one call of a system function fail, after the calls to skip.
 * \param fault Failure of the function, like #setsockopt_fault.
 * \param skip Calls that still reach the system before the failure.
 * \param result Result of the failing call, -1, or 0 for a poll() that ends at once.
 * \param error errno of the failing call.
 */
static inline void fail_system_call(struct SystemFault *fault, int skip, int result, int error)
{
    *fault = (struct SystemFault) {.nfailures = 1, .skip = skip, .result = result, .error = error};
}

/**
 * \brief Disarms every failure, so a failure that a test left armed never reaches the next tests.
 */
static inline void clear_system_faults(void)
{
    setsockopt_fault.nfailures = 0;
    getsockopt_fault.nfailures = 0;
    getsockname_fault.nfailures = 0;
    getpeername_fault.nfailures = 0;
    listen_fault.nfailures = 0;
    poll_fault.nfailures = 0;
    shutdown_fault.nfailures = 0;
    sendmsg_fault.nfailures = 0;
}

#endif /* !VMNL_NET_SOCKET_SYSTEM_FAULTS_H */
