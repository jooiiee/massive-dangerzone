<?php
/**
 * Enskilt inlägg
 *
 * @package RadioScouter
 */

get_header();
?>

<main id="primary" class="site-main">
	<?php
	while ( have_posts() ) :
		the_post();
		?>
		<article id="post-<?php the_ID(); ?>" <?php post_class( 'entry' ); ?>>
			<header class="entry-header container container--narrow">
				<div class="entry-meta-top">
					<?php radioscouter_category_badges( true, true ); ?>
					<?php radioscouter_posted_on(); ?>
				</div>

				<?php the_title( '<h1 class="entry-title">', '</h1>' ); ?>

				<?php if ( get_the_author() ) : ?>
					<p class="entry-byline">
						<?php echo esc_html( radioscouter_option( 'byline_prefix' ) ); ?>
						<a href="<?php echo esc_url( get_author_posts_url( get_the_author_meta( 'ID' ) ) ); ?>"><?php the_author(); ?></a>
					</p>
				<?php endif; ?>
			</header>

			<?php if ( has_post_thumbnail() ) : ?>
				<figure class="entry-thumbnail container container--narrow">
					<?php the_post_thumbnail( 'large' ); ?>
				</figure>
			<?php endif; ?>

			<div class="entry-content">
				<?php
				the_content();
				wp_link_pages();
				?>
			</div>

			<?php if ( has_tag() ) : ?>
				<footer class="entry-footer container container--narrow">
					<?php the_tags( '<p class="entry-tags">' . esc_html( radioscouter_option( 'tags_label' ) ) . ' ', ', ', '</p>' ); ?>
				</footer>
			<?php endif; ?>
		</article>

		<div class="container container--narrow">
			<?php
			the_post_navigation(
				array(
					'prev_text' => '<span class="nav-label">' . esc_html( radioscouter_option( 'prev_post_label' ) ) . '</span><span class="nav-title">%title</span>',
					'next_text' => '<span class="nav-label">' . esc_html( radioscouter_option( 'next_post_label' ) ) . '</span><span class="nav-title">%title</span>',
				)
			);
			?>
		</div>
		<?php
	endwhile;
	?>
</main>

<?php
get_footer();
