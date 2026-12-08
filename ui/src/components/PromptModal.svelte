<script>
    import { createEventDispatcher } from "svelte";

    export let title = "";
    export let initialValue = "";
    export let confirmMode = false; // true for delete confirmation

    const dispatch = createEventDispatcher();

    let value = initialValue;
    let input;

    function submit ()
    {
        dispatch("submit", { value });
    }

    function onKey (e)
    {
        if (e.key === "Enter")
            submit();
        if (e.key === "Escape")
            dispatch("cancel");
    }

    // Focus the input when the modal opens.
    $: if (input && ! confirmMode)
        input.focus();
</script>

<svelte:window on:keydown={onKey} />

<div class="overlay" on:click|self={() => dispatch("cancel")}>
    <div class="modal">
        <div class="title">{title}</div>

        {#if confirmMode}
            <div class="message"><slot /></div>
        {:else}
            <input bind:this={input} type="text" bind:value spellcheck="false" />
        {/if}

        <div class="buttons">
            <button on:click={() => dispatch("cancel")}>Cancel</button>
            <button class="primary" on:click={submit}>{confirmMode ? "Delete" : "Save"}</button>
        </div>
    </div>
</div>

<style>
    .overlay {
        position: fixed;
        inset: 0;
        background: rgba(0, 0, 0, 0.55);
        display: flex;
        align-items: center;
        justify-content: center;
        z-index: 100;
    }

    .modal {
        background: #1c1f26;
        border: 1px solid #3a3f4c;
        border-radius: 8px;
        padding: 16px;
        width: 320px;
        display: flex;
        flex-direction: column;
        gap: 12px;
    }

    .title {
        font-size: 13px;
        font-weight: 600;
        color: #d6dae2;
    }

    .message {
        font-size: 12px;
        color: #8b93a3;
    }

    input {
        background: #23262e;
        color: #d6dae2;
        border: 1px solid #3a3f4c;
        border-radius: 4px;
        font-size: 13px;
        padding: 7px 8px;
        width: 100%;
    }

    input:focus {
        outline: 1px solid #e8a33d;
    }

    .buttons {
        display: flex;
        gap: 8px;
        justify-content: flex-end;
    }

    .buttons button {
        background: #23262e;
        color: #d6dae2;
        border: 1px solid #3a3f4c;
        border-radius: 4px;
        font-size: 12px;
        padding: 6px 14px;
        cursor: pointer;
    }

    .buttons button.primary {
        border-color: #e8a33d;
        color: #e8a33d;
    }

    .buttons button:hover {
        background: #2a2e38;
    }
</style>