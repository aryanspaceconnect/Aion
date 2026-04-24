use pyo3::prelude::*;
use reqwest::blocking::Client;
use std::time::Duration;

/// Fetches a URL and returns the content as a string.
#[pyfunction]
fn fetch_url(url: &str) -> PyResult<String> {
    let client = Client::builder()
        .timeout(Duration::from_secs(5))
        .build()
        .map_err(|e| PyErr::new::<pyo3::exceptions::PyRuntimeError, _>(e.to_string()))?;

    let resp = client.get(url)
        .send()
        .map_err(|e| PyErr::new::<pyo3::exceptions::PyConnectionError, _>(e.to_string()))?;

    let text = resp.text()
        .map_err(|e| PyErr::new::<pyo3::exceptions::PyValueError, _>(e.to_string()))?;

    Ok(text)
}

/// A Python module implemented in Rust.
#[pymodule]
fn rust_fetcher(_py: Python, m: &PyModule) -> PyResult<()> {
    m.add_function(wrap_pyfunction!(fetch_url, m)?)?;
    Ok(())
}
