pragma Singleton
import QtQuick

// Day arithmetic on local dates. Everything stays at local midnight and is
// stored as yyyy-MM-dd, so time zones never shift a task to another day.
QtObject {
    function midnight(d) { return new Date(d.getFullYear(), d.getMonth(), d.getDate()) }
    function today() { return midnight(new Date()) }
    function add(d, n) { return new Date(d.getFullYear(), d.getMonth(), d.getDate() + n) }
    function addMonths(d, n) {
        const last = new Date(d.getFullYear(), d.getMonth() + n + 1, 0).getDate()
        return new Date(d.getFullYear(), d.getMonth() + n, Math.min(d.getDate(), last))
    }
    function pad(n) { return (n < 10 ? "0" : "") + n }
    function iso(d) { return d.getFullYear() + "-" + pad(d.getMonth() + 1) + "-" + pad(d.getDate()) }
    function fromIso(s) { const p = s.split("-"); return new Date(+p[0], +p[1] - 1, +p[2]) }
    function same(a, b) { return iso(a) === iso(b) }
    function between(a, b) { return Math.round((midnight(b) - midnight(a)) / 86400000) }
    function capital(s) { return s.length ? s.charAt(0).toLocaleUpperCase() + s.slice(1) : s }
}
