"""
Smart Vehicle Rental Management System - Full-Stack Web Backend
Uses Python 3 standard library (ThreadingHTTPServer) and shares the Data/ files
with the C++17 console application.
"""

from __future__ import annotations

import json
import mimetypes
import os
import re
import secrets
import threading
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any
from urllib.parse import unquote, urlparse

BASE_DIR = Path(__file__).resolve().parent
WEB_DIR = BASE_DIR / "web"
DATA_DIR = BASE_DIR / "Data"
INVOICES_DIR = DATA_DIR / "Invoices"
VEHICLES_FILE = DATA_DIR / "vehicles.txt"
CUSTOMERS_FILE = DATA_DIR / "customers.txt"
RENTALS_FILE = DATA_DIR / "rentals.txt"

ADMIN_USER = "admin"
ADMIN_PASS = "admin123"
LATE_FEE_MULTIPLIER = 1.5
PORT = int(os.environ.get("PORT", "8000"))

DATA_LOCK = threading.Lock()
ADMIN_TOKENS: set[str] = set()


def ensure_dirs() -> None:
    DATA_DIR.mkdir(parents=True, exist_ok=True)
    INVOICES_DIR.mkdir(parents=True, exist_ok=True)


def sanitize_text(value: Any, min_len: int = 1, max_len: int = 80) -> str:
    if not isinstance(value, str):
        raise ValueError("Value must be text.")
    cleaned = value.strip()
    if len(cleaned) < min_len or len(cleaned) > max_len:
        raise ValueError(f"Text length must be between {min_len} and {max_len} characters.")
    if "|" in cleaned:
        raise ValueError("The '|' character is reserved and cannot be used.")
    return cleaned


def normalize_phone(value: Any) -> str:
    raw = sanitize_text(value, 10, 16)
    has_plus = raw.startswith("+")
    body = raw[1:] if has_plus else raw
    if not all(ch.isdigit() or ch in " -" for ch in body):
        raise ValueError("Phone number may only contain digits, spaces, hyphens, or leading '+'.")
    digits = "".join(ch for ch in body if ch.isdigit())
    if len(digits) < 10 or len(digits) > 15:
        raise ValueError("Phone number must contain 10 to 15 digits.")
    return ("+" if has_plus else "") + digits


def load_vehicles() -> list[dict[str, Any]]:
    ensure_dirs()
    vehicles: list[dict[str, Any]] = []
    if not VEHICLES_FILE.exists():
        return vehicles

    text = VEHICLES_FILE.read_text(encoding="utf-8-sig")
    for raw_line in text.splitlines():
        line = raw_line.strip()
        if not line:
            continue
        parts = [p.strip() for p in line.split("|")]
        if len(parts) < 6:
            continue
        try:
            v_type = parts[0]
            v_id = int(parts[1])
            model = parts[2]
            rent = float(parts[3])
            available = parts[4] == "1"
            extra = int(parts[5])
            if v_type not in ("Car", "Bike") or v_id <= 0 or not model or rent <= 0 or extra <= 0:
                continue
            vehicles.append(
                {
                    "id": v_id,
                    "type": v_type,
                    "model": model,
                    "rentPerDay": round(rent, 2),
                    "available": available,
                    "extra": extra,
                    "details": f"{extra} seats" if v_type == "Car" else f"{extra} CC",
                }
            )
        except ValueError:
            continue
    return vehicles


def seed_vehicles_if_empty() -> None:
    vehicles = load_vehicles()
    if vehicles:
        return
    defaults = [
        {
            "id": 1,
            "type": "Car",
            "model": "Maruti Swift",
            "rentPerDay": 1500.0,
            "available": True,
            "extra": 5,
            "details": "5 seats",
        },
        {
            "id": 2,
            "type": "Car",
            "model": "Hyundai i20",
            "rentPerDay": 1800.0,
            "available": True,
            "extra": 5,
            "details": "5 seats",
        },
        {
            "id": 3,
            "type": "Bike",
            "model": "Honda Activa",
            "rentPerDay": 400.0,
            "available": True,
            "extra": 110,
            "details": "110 CC",
        },
        {
            "id": 4,
            "type": "Bike",
            "model": "Royal Enfield 350",
            "rentPerDay": 900.0,
            "available": True,
            "extra": 350,
            "details": "350 CC",
        },
    ]
    save_vehicles(defaults)


def save_vehicles(vehicles: list[dict[str, Any]]) -> None:
    ensure_dirs()
    lines = [
        f"{v['type']}|{v['id']}|{v['model']}|{v['rentPerDay']:.2f}|"
        f"{1 if v['available'] else 0}|{v['extra']}"
        for v in vehicles
    ]
    VEHICLES_FILE.write_text("\n".join(lines) + ("\n" if lines else ""), encoding="utf-8")


def load_customers() -> list[dict[str, Any]]:
    ensure_dirs()
    customers: list[dict[str, Any]] = []
    if not CUSTOMERS_FILE.exists():
        return customers

    text = CUSTOMERS_FILE.read_text(encoding="utf-8-sig")
    for raw_line in text.splitlines():
        line = raw_line.strip()
        if not line:
            continue
        parts = [p.strip() for p in line.split("|")]
        if len(parts) < 3:
            continue
        try:
            c_id = int(parts[0])
            if c_id <= 0 or not parts[1] or not parts[2]:
                continue
            customers.append({"id": c_id, "name": parts[1], "phone": parts[2]})
        except ValueError:
            continue
    return customers


def save_customers(customers: list[dict[str, Any]]) -> None:
    ensure_dirs()
    lines = [f"{c['id']}|{c['name']}|{c['phone']}" for c in customers]
    CUSTOMERS_FILE.write_text("\n".join(lines) + ("\n" if lines else ""), encoding="utf-8")


def load_rentals() -> list[dict[str, Any]]:
    ensure_dirs()
    rentals: list[dict[str, Any]] = []
    if not RENTALS_FILE.exists():
        return rentals

    text = RENTALS_FILE.read_text(encoding="utf-8-sig")
    for raw_line in text.splitlines():
        line = raw_line.strip()
        if not line:
            continue
        parts = [p.strip() for p in line.split("|")]
        try:
            if len(parts) == 10:
                r_id = int(parts[0])
                c_id = int(parts[1])
                v_id = int(parts[2])
                planned = int(parts[3])
                actual = int(parts[4])
                rate = float(parts[5])
                base = float(parts[6])
                late = float(parts[7])
                total = float(parts[8])
                returned = parts[9] == "1"
            elif len(parts) == 6:
                r_id = int(parts[0])
                c_id = int(parts[1])
                v_id = int(parts[2])
                planned = int(parts[3])
                total = float(parts[4])
                returned = parts[5] == "1"
                actual = planned if returned else 0
                rate = total / planned if planned > 0 else 0.0
                base = total
                late = 0.0
            else:
                continue

            if r_id <= 0 or c_id <= 0 or v_id <= 0 or planned <= 0 or rate <= 0:
                continue
            rentals.append(
                {
                    "rentalId": r_id,
                    "customerId": c_id,
                    "vehicleId": v_id,
                    "plannedDays": planned,
                    "actualDays": actual,
                    "rentPerDay": round(rate, 2),
                    "baseTotal": round(base, 2),
                    "lateFee": round(late, 2),
                    "finalTotal": round(total, 2),
                    "returned": returned,
                }
            )
        except ValueError:
            continue
    return rentals


def save_rentals(rentals: list[dict[str, Any]]) -> None:
    ensure_dirs()
    lines = [
        f"{r['rentalId']}|{r['customerId']}|{r['vehicleId']}|"
        f"{r['plannedDays']}|{r['actualDays']}|{r['rentPerDay']:.2f}|"
        f"{r['baseTotal']:.2f}|{r['lateFee']:.2f}|{r['finalTotal']:.2f}|"
        f"{1 if r['returned'] else 0}"
        for r in rentals
    ]
    RENTALS_FILE.write_text("\n".join(lines) + ("\n" if lines else ""), encoding="utf-8")


def format_invoice_text(
    rental: dict[str, Any],
    customer: dict[str, Any] | None,
    vehicle: dict[str, Any] | None,
) -> str:
    cust_name = customer["name"] if customer else "Unknown"
    cust_phone = customer["phone"] if customer else "N/A"
    veh_type = vehicle["type"] if vehicle else "Vehicle"
    veh_model = vehicle["model"] if vehicle else f"ID #{rental['vehicleId']}"

    if not rental["returned"]:
        return (
            "\n============ RENTAL BOOKING RECEIPT ============\n"
            f"Rental ID      : #{rental['rentalId']}\n"
            "Status         : Active\n"
            "------------------------------------------------\n"
            f"Customer       : {cust_name} (ID: {rental['customerId']})\n"
            f"Phone          : {cust_phone}\n"
            f"Vehicle        : [{veh_type}] {veh_model} (ID: {rental['vehicleId']})\n"
            "------------------------------------------------\n"
            f"Planned Days   : {rental['plannedDays']}\n"
            f"Rent Per Day   : Rs. {rental['rentPerDay']:.2f}\n"
            f"Estimated Total: Rs. {rental['baseTotal']:.2f}\n"
            "Late Fee Policy: 1.5x daily rent per extra day\n"
            "================================================\n"
        )

    extra_days = max(0, rental["actualDays"] - rental["plannedDays"])
    return (
        "\n================ FINAL INVOICE =================\n"
        f"Invoice / Rental ID : #{rental['rentalId']}\n"
        "Status              : Returned (Paid)\n"
        "------------------------------------------------\n"
        f"Customer            : {cust_name} (ID: {rental['customerId']})\n"
        f"Phone               : {cust_phone}\n"
        f"Vehicle             : [{veh_type}] {veh_model} (ID: {rental['vehicleId']})\n"
        "------------------------------------------------\n"
        f"Planned Days        : {rental['plannedDays']}\n"
        f"Actual Days Used    : {rental['actualDays']}\n"
        f"Extra / Late Days   : {extra_days}\n"
        f"Rate Per Day        : Rs. {rental['rentPerDay']:.2f}\n"
        f"Base Rental Charge  : Rs. {rental['baseTotal']:.2f}\n"
        f"Late Fee (1.5x/day) : Rs. {rental['lateFee']:.2f}\n"
        "------------------------------------------------\n"
        f"GRAND TOTAL         : Rs. {rental['finalTotal']:.2f}\n"
        "================================================\n"
    )


def build_state_payload() -> dict[str, Any]:
    vehicles = load_vehicles()
    customers = load_customers()
    rentals = load_rentals()

    cust_map = {c["id"]: c for c in customers}
    veh_map = {v["id"]: v for v in vehicles}

    enriched_rentals = []
    for r in rentals:
        c = cust_map.get(r["customerId"])
        v = veh_map.get(r["vehicleId"])
        enriched_rentals.append(
            {
                **r,
                "customerName": c["name"] if c else "Unknown",
                "customerPhone": c["phone"] if c else "N/A",
                "vehicleType": v["type"] if v else "Vehicle",
                "vehicleModel": v["model"] if v else f"ID #{r['vehicleId']}",
            }
        )

    returned_rentals = [r for r in rentals if r["returned"]]
    active_rentals = [r for r in rentals if not r["returned"]]
    summary = {
        "totalVehicles": len(vehicles),
        "availableVehicles": sum(1 for v in vehicles if v["available"]),
        "totalCustomers": len(customers),
        "totalRentals": len(rentals),
        "activeRentals": len(active_rentals),
        "returnedRentals": len(returned_rentals),
        "baseRevenue": round(sum(r["baseTotal"] for r in returned_rentals), 2),
        "lateFeeRevenue": round(sum(r["lateFee"] for r in returned_rentals), 2),
        "totalRevenue": round(sum(r["finalTotal"] for r in returned_rentals), 2),
    }

    return {
        "vehicles": vehicles,
        "customers": customers,
        "rentals": enriched_rentals,
        "summary": summary,
    }


class RentalHandler(BaseHTTPRequestHandler):
    server_version = "SmartVehicleRentalHTTP/1.0"

    def log_message(self, format: str, *args: Any) -> None:
        return  # Keep server output clean

    def send_json(self, status: int, payload: dict[str, Any]) -> None:
        raw = json.dumps(payload).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(raw)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(raw)

    def read_json_body(self) -> dict[str, Any]:
        length = int(self.headers.get("Content-Length", "0"))
        if length <= 0 or length > 1_000_000:
            raise ValueError("Request body is empty or too large.")
        raw = self.rfile.read(length)
        data = json.loads(raw.decode("utf-8"))
        if not isinstance(data, dict):
            raise ValueError("JSON payload must be an object.")
        return data

    def is_admin(self) -> bool:
        token = self.headers.get("X-Admin-Token", "").strip()
        return bool(token and token in ADMIN_TOKENS)

    def serve_static(self, req_path: str) -> None:
        rel = "index.html" if req_path in ("/", "") else req_path.lstrip("/")
        target = (WEB_DIR / rel).resolve()
        if not str(target).startswith(str(WEB_DIR.resolve())) or not target.is_file():
            self.send_json(HTTPStatus.NOT_FOUND, {"error": "File not found."})
            return

        mime, _ = mimetypes.guess_type(str(target))
        content = target.read_bytes()
        self.send_response(HTTPStatus.OK)
        self.send_header("Content-Type", f"{mime or 'application/octet-stream'}; charset=utf-8")
        self.send_header("Content-Length", str(len(content)))
        self.end_headers()
        self.wfile.write(content)

    def do_GET(self) -> None:
        parsed = urlparse(self.path)
        path = unquote(parsed.path)

        if path == "/api/state":
            with DATA_LOCK:
                self.send_json(HTTPStatus.OK, build_state_payload())
            return

        match = re.fullmatch(r"/api/invoices/(\d+)", path)
        if match:
            rental_id = int(match.group(1))
            with DATA_LOCK:
                rentals = load_rentals()
                rental = next((r for r in rentals if r["rentalId"] == rental_id), None)
                if not rental:
                    self.send_json(HTTPStatus.NOT_FOUND, {"error": "Rental not found."})
                    return
                customers = load_customers()
                vehicles = load_vehicles()
                cust = next((c for c in customers if c["id"] == rental["customerId"]), None)
                veh = next((v for v in vehicles if v["id"] == rental["vehicleId"]), None)
                invoice_text = format_invoice_text(rental, cust, veh)
                self.send_json(
                    HTTPStatus.OK,
                    {"rentalId": rental_id, "invoiceText": invoice_text, "rental": rental},
                )
            return

        self.serve_static(path)

    def do_POST(self) -> None:
        parsed = urlparse(self.path)
        path = unquote(parsed.path)

        try:
            body = self.read_json_body()
        except (ValueError, json.JSONDecodeError) as exc:
            self.send_json(HTTPStatus.BAD_REQUEST, {"error": str(exc)})
            return

        if path == "/api/admin/login":
            username = str(body.get("username", "")).strip()
            password = str(body.get("password", "")).strip()
            if username != ADMIN_USER or password != ADMIN_PASS:
                self.send_json(HTTPStatus.UNAUTHORIZED, {"error": "Invalid admin credentials."})
                return
            token = secrets.token_hex(16)
            ADMIN_TOKENS.add(token)
            self.send_json(HTTPStatus.OK, {"token": token, "username": username})
            return

        if path == "/api/customers":
            try:
                name = sanitize_text(body.get("name"), 2, 50)
                phone = normalize_phone(body.get("phone"))
            except ValueError as exc:
                self.send_json(HTTPStatus.BAD_REQUEST, {"error": str(exc)})
                return

            with DATA_LOCK:
                customers = load_customers()
                next_id = max((c["id"] for c in customers), default=0) + 1
                customer = {"id": next_id, "name": name, "phone": phone}
                customers.append(customer)
                save_customers(customers)
                self.send_json(HTTPStatus.CREATED, {"customer": customer, "state": build_state_payload()})
            return

        if path == "/api/vehicles":
            if not self.is_admin():
                self.send_json(HTTPStatus.UNAUTHORIZED, {"error": "Admin login required."})
                return
            try:
                v_type = sanitize_text(body.get("type"), 3, 10)
                if v_type not in ("Car", "Bike"):
                    raise ValueError("Vehicle type must be 'Car' or 'Bike'.")
                model = sanitize_text(body.get("model"), 2, 40)
                rent = float(body.get("rentPerDay", 0))
                if rent <= 0 or rent > 500000:
                    raise ValueError("Rent per day must be between 1 and 500000.")
                extra = int(body.get("extra", 0))
                if v_type == "Car" and (extra < 1 or extra > 60):
                    raise ValueError("Car seats must be between 1 and 60.")
                if v_type == "Bike" and (extra < 50 or extra > 2500):
                    raise ValueError("Bike engine capacity must be between 50 and 2500 CC.")
            except (ValueError, TypeError) as exc:
                self.send_json(HTTPStatus.BAD_REQUEST, {"error": str(exc)})
                return

            with DATA_LOCK:
                vehicles = load_vehicles()
                next_id = max((v["id"] for v in vehicles), default=0) + 1
                vehicle = {
                    "id": next_id,
                    "type": v_type,
                    "model": model,
                    "rentPerDay": round(rent, 2),
                    "available": True,
                    "extra": extra,
                    "details": f"{extra} seats" if v_type == "Car" else f"{extra} CC",
                }
                vehicles.append(vehicle)
                save_vehicles(vehicles)
                self.send_json(HTTPStatus.CREATED, {"vehicle": vehicle, "state": build_state_payload()})
            return

        if path == "/api/rentals":
            try:
                customer_id = int(body.get("customerId", 0))
                vehicle_id = int(body.get("vehicleId", 0))
                planned_days = int(body.get("plannedDays", 0))
                if planned_days < 1 or planned_days > 365:
                    raise ValueError("Planned rental days must be between 1 and 365.")
            except (ValueError, TypeError) as exc:
                self.send_json(HTTPStatus.BAD_REQUEST, {"error": str(exc)})
                return

            with DATA_LOCK:
                customers = load_customers()
                vehicles = load_vehicles()
                rentals = load_rentals()

                cust = next((c for c in customers if c["id"] == customer_id), None)
                if not cust:
                    self.send_json(HTTPStatus.NOT_FOUND, {"error": "Customer not found."})
                    return
                veh = next((v for v in vehicles if v["id"] == vehicle_id), None)
                if not veh:
                    self.send_json(HTTPStatus.NOT_FOUND, {"error": "Vehicle not found."})
                    return
                if not veh["available"]:
                    self.send_json(HTTPStatus.CONFLICT, {"error": "Vehicle is currently rented."})
                    return

                next_id = max((r["rentalId"] for r in rentals), default=0) + 1
                rate = veh["rentPerDay"]
                base = round(rate * planned_days, 2)
                rental = {
                    "rentalId": next_id,
                    "customerId": customer_id,
                    "vehicleId": vehicle_id,
                    "plannedDays": planned_days,
                    "actualDays": 0,
                    "rentPerDay": round(rate, 2),
                    "baseTotal": base,
                    "lateFee": 0.0,
                    "finalTotal": base,
                    "returned": False,
                }
                veh["available"] = False
                rentals.append(rental)
                save_vehicles(vehicles)
                save_rentals(rentals)

                receipt = format_invoice_text(rental, cust, veh)
                self.send_json(
                    HTTPStatus.CREATED,
                    {"rental": rental, "receiptText": receipt, "state": build_state_payload()},
                )
            return

        match = re.fullmatch(r"/api/rentals/(\d+)/return", path)
        if match:
            rental_id = int(match.group(1))
            try:
                actual_days = int(body.get("actualDays", 0))
                if actual_days < 1 or actual_days > 730:
                    raise ValueError("Actual days used must be between 1 and 730.")
            except (ValueError, TypeError) as exc:
                self.send_json(HTTPStatus.BAD_REQUEST, {"error": str(exc)})
                return

            with DATA_LOCK:
                rentals = load_rentals()
                vehicles = load_vehicles()
                customers = load_customers()

                rental = next((r for r in rentals if r["rentalId"] == rental_id), None)
                if not rental:
                    self.send_json(HTTPStatus.NOT_FOUND, {"error": "Rental record not found."})
                    return
                if rental["returned"]:
                    self.send_json(HTTPStatus.CONFLICT, {"error": "Rental is already returned."})
                    return

                extra_days = max(0, actual_days - rental["plannedDays"])
                late_fee = round(extra_days * rental["rentPerDay"] * LATE_FEE_MULTIPLIER, 2)
                rental["actualDays"] = actual_days
                rental["lateFee"] = late_fee
                rental["finalTotal"] = round(rental["baseTotal"] + late_fee, 2)
                rental["returned"] = True

                veh = next((v for v in vehicles if v["id"] == rental["vehicleId"]), None)
                if veh:
                    veh["available"] = True

                cust = next((c for c in customers if c["id"] == rental["customerId"]), None)

                save_vehicles(vehicles)
                save_rentals(rentals)

                invoice_text = format_invoice_text(rental, cust, veh)
                ensure_dirs()
                (INVOICES_DIR / f"invoice_{rental_id}.txt").write_text(invoice_text, encoding="utf-8")

                self.send_json(
                    HTTPStatus.OK,
                    {"rental": rental, "invoiceText": invoice_text, "state": build_state_payload()},
                )
            return

        self.send_json(HTTPStatus.NOT_FOUND, {"error": "Unknown API endpoint."})

    def do_DELETE(self) -> None:
        parsed = urlparse(self.path)
        path = unquote(parsed.path)
        match = re.fullmatch(r"/api/vehicles/(\d+)", path)
        if not match:
            self.send_json(HTTPStatus.NOT_FOUND, {"error": "Unknown API endpoint."})
            return

        if not self.is_admin():
            self.send_json(HTTPStatus.UNAUTHORIZED, {"error": "Admin login required."})
            return

        vehicle_id = int(match.group(1))
        with DATA_LOCK:
            vehicles = load_vehicles()
            target = next((v for v in vehicles if v["id"] == vehicle_id), None)
            if not target:
                self.send_json(HTTPStatus.NOT_FOUND, {"error": "Vehicle not found."})
                return
            if not target["available"]:
                self.send_json(HTTPStatus.CONFLICT, {"error": "Cannot remove a currently rented vehicle."})
                return
            vehicles = [v for v in vehicles if v["id"] != vehicle_id]
            save_vehicles(vehicles)
            self.send_json(HTTPStatus.OK, {"state": build_state_payload()})


def main() -> None:
    seed_vehicles_if_empty()
    server = ThreadingHTTPServer(("127.0.0.1", PORT), RentalHandler)
    print(f"Smart Vehicle Rental Web App running at http://127.0.0.1:{PORT}", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nShutting down server...")
        server.server_close()


if __name__ == "__main__":
    main()
