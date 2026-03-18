export interface OBDQueryResult {
    success: boolean;
    status: number;
    payload: string;
    value?: number;
}
