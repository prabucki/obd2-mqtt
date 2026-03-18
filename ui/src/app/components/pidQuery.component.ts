/*
 * This program is free software; you can use it, redistribute it
 * and / or modify it under the terms of the GNU General Public License
 * (GPL) as published by the Free Software Foundation; either version 3
 * of the License or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 *  WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program, in a file called gpl.txt or license.txt.
 *  If not, write to the Free Software Foundation Inc.,
 *  59 Temple Place - Suite 330, Boston, MA  02111-1307 USA
 */

import { Component, inject } from "@angular/core";
import { FormControl, FormGroup, ReactiveFormsModule, Validators } from "@angular/forms";
import { ApiService } from "../services/api.service";
import { ToastService } from "../services/toast.service";
import { OBDQueryResult } from "../definitions";

interface QueryHistoryEntry {
    timestamp: Date;
    query: string;
    result: OBDQueryResult;
}

@Component({
    selector: "ui-pid-query",
    templateUrl: "./pidQuery.component.html",
    standalone: false
})
export class PidQueryComponent {

    mode: "raw" | "pid" = "pid";
    querying = false;
    history: QueryHistoryEntry[] = [];

    rawForm = new FormGroup({
        command: new FormControl<string>("", [Validators.required, Validators.maxLength(63)])
    });

    pidForm = new FormGroup({
        service: new FormControl<number>(1, [Validators.required, Validators.min(0), Validators.max(255)]),
        pid: new FormControl<number>(0, [Validators.required, Validators.min(0), Validators.max(65535)]),
        header: new FormControl<number>(0, [Validators.min(0)]),
        responses: new FormControl<number>(1, [Validators.min(0), Validators.max(16)]),
        bytes: new FormControl<number>(2, [Validators.min(1), Validators.max(16)])
    });

    private $api = inject(ApiService);
    private toast = inject(ToastService);

    onModeChange(mode: "raw" | "pid") {
        this.mode = mode;
    }

    submitRaw() {
        if (this.rawForm.invalid || this.querying) return;
        this.querying = true;
        const command = this.rawForm.value.command;
        this.$api.queryOBDCommand(command).subscribe({
            next: (result) => {
                this.history.unshift({timestamp: new Date(), query: command, result});
                this.querying = false;
            },
            error: (err) => {
                this.toast.show({text: err.error?.error || err.message, classname: "bg-danger text-light", delay: 5000});
                this.querying = false;
            }
        });
    }

    submitPid() {
        if (this.pidForm.invalid || this.querying) return;
        this.querying = true;
        const v = this.pidForm.value;
        const queryStr = `Service 0x${v.service.toString(16).toUpperCase()} PID 0x${v.pid.toString(16).toUpperCase()}`
            + (v.header > 0 ? ` Header 0x${v.header.toString(16).toUpperCase()}` : "");
        this.$api.queryOBDPid(v.service, v.pid, v.header, v.responses, v.bytes).subscribe({
            next: (result) => {
                this.history.unshift({timestamp: new Date(), query: queryStr, result});
                this.querying = false;
            },
            error: (err) => {
                this.toast.show({text: err.error?.error || err.message, classname: "bg-danger text-light", delay: 5000});
                this.querying = false;
            }
        });
    }

    clearHistory() {
        this.history = [];
    }

    formatHex(value: number, digits: number = 2): string {
        return "0x" + value.toString(16).toUpperCase().padStart(digits, "0");
    }
}
