/**
 * Gör om formaterade textfält i Customizern till WordPress textredigerare.
 *
 * Redigeraren startas först när fältets sektion öppnas (TinyMCE behöver en
 * synlig textruta). Ändringar skickas till inställningen, med en kort
 * fördröjning så att förhandsvisningen inte laddas om vid varje tangenttryck.
 *
 * @package RadioScouter
 */
( function ( api, $ ) {
	api.controlConstructor.radioscouter_richtext = api.Control.extend( {
		ready: function () {
			var control = this;
			var started = false;
			var timer;

			function start() {
				var textarea = control.container.find( 'textarea.radioscouter-richtext' );
				var id = textarea.attr( 'id' );

				if ( started || ! id || ! window.wp || ! window.wp.editor ) {
					return;
				}
				started = true;

				function push() {
					clearTimeout( timer );
					timer = setTimeout( function () {
						control.setting.set( window.wp.editor.getContent( id ) );
					}, 400 );
				}

				window.wp.editor.initialize( id, {
					tinymce: {
						wpautop: true,
						toolbar1: 'formatselect,bold,italic,link,bullist,numlist,undo,redo',
						block_formats: 'Stycke=p;Rubrik 2=h2;Rubrik 3=h3;Rubrik 4=h4',
						setup: function ( editor ) {
							editor.on( 'change keyup input', push );
						}
					},
					quicktags: { buttons: 'strong,em,link,ul,ol,li' },
					mediaButtons: false
				} );

				// Fliken "Text" (HTML) använder själva textrutan.
				textarea.on( 'input change', push );
			}

			control.deferred.embedded.done( function () {
				api.section( control.section(), function ( section ) {
					if ( section.expanded() ) {
						start();
					}
					section.expanded.bind( function ( expanded ) {
						if ( expanded ) {
							setTimeout( start, 50 );
						}
					} );
				} );
			} );
		}
	} );
}( wp.customize, jQuery ) );
